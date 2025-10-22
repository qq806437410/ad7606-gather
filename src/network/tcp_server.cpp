#include "tcp_server.h"
#include <iostream>
#include <iomanip>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <thread>
#include <random>
#include <string>
#include <sstream>
#include <algorithm>
#include "../protocol/receive.h"
#include "../protocol/Encoder.h"
#include "../AD7606App.h"

extern bool air_calibration_valid;
extern bool wire_calibration_valid;
extern int air_sum;
extern int wire_sum;

// 全局AD7606实例
extern AD7606App gather1;

TCPServer::TCPServer(int port) : port(port), running(false), sending(false), advalue(0),
                                 validState(-1), isEncoderMode(false),
                                 send_interval_us(10000) {
    last_send_time = std::chrono::steady_clock::now();
    last_encoder_trigger = 0;  // 初始化编码器触发状态


    freq_start_time = std::chrono::steady_clock::now(); 
}

TCPServer::~TCPServer() {
    stop();
}

void TCPServer::start() 
{
    std::cerr << "void TCPServer::start() in>" << std::endl;
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        perror("socket");
        std::cerr << "Failed to create TCP socket" << std::endl;
        exit(EXIT_FAILURE);
    }

    // 设置SO_REUSEADDR选项
    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        std::cerr << "Failed to set SO_REUSEADDR" << std::endl;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        std::cerr << "Failed to bind TCP socket" << std::endl;
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    if (listen(serverSocket, 5) < 0) {
        perror("listen");
        std::cerr << "Failed to listen on TCP socket" << std::endl;
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    running = true;
    std::cout << "TCP server started on port " << port << std::endl;

    try {
        std::thread acceptor(&TCPServer::acceptConnections, this);
        acceptor.detach();
    } catch (const std::exception& e) {
        std::cerr << "Failed to create acceptor thread: " << e.what() << std::endl;
        close(serverSocket);
        exit(EXIT_FAILURE);
    }
}

void TCPServer::stop() 
{
    // running = false;
    // sending = false;  // 停止发送
    // receive_data('P');
    // close(serverSocket);
    // for (auto& thread : clientThreads) {
    //     if (thread.joinable()) thread.join();
    // }
    // clientThreads.clear();
        running = false;
    sending = false;
    receive_data('P');
    
    // 先关闭服务器 socket，解除 accept 阻塞
    if (serverSocket != -1) {
        close(serverSocket);
        serverSocket = -1;
    }

    // 清理客户端线程（只 join 可 join 的线程）
    std::lock_guard<std::mutex> lock(socketMutex);  // 避免与关闭 socket 冲突
    for (auto& thread : clientThreads) {
        if (thread.joinable()) {
            try {
                thread.join();  // 等待线程结束
            } catch (const std::exception& e) {
                std::cerr << "线程 join 失败: " << e.what() << std::endl;
            }
        }
    }
    clientThreads.clear();  // 清空线程容器
    socketClosed.clear();   // 清空 socket 状态记录
}

void TCPServer::acceptConnections() 
{
    while (running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
        
        if (clientSocket < 0) {
            if (running) {
                perror("accept");
                std::cerr << "Failed to accept client connection" << std::endl;
            }
            continue;
        }

        std::cout << "New client connected: " << inet_ntoa(clientAddr.sin_addr) << ":" << ntohs(clientAddr.sin_port) << std::endl;

        clientThreads.emplace_back(&TCPServer::handleClientRecv, this, clientSocket);
        clientThreads.emplace_back(&TCPServer::handleClientSend, this, clientSocket);
    }
    std::cout << "TCP server stopped accepting connections" << std::endl;
}

void TCPServer::handleClientSend(int clientSocket) {
    std::cout << "Send thread started for client " << clientSocket << std::endl;
    
    while(running) {
        if (sending) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                now - last_send_time).count();
            
            if (elapsed >= send_interval_us) {
                last_send_time = now;
                
                bool shouldSend = true;
                
                // 编码器模式检查（如果启用）
                if (isEncoderMode) {
                    // 1. 检查编码器是否停止
                    long long current_time = std::chrono::duration_cast<std::chrono::microseconds>(
                        now.time_since_epoch()).count();  // 统一使用steady_clock时间
                    
                    if (current_time - last_pulse_time > STOP_DELAY_MS * 1000) {  // 转换为微秒
                        std::cerr << "编码器已停止，暂停发送" << std::endl;
                        shouldSend = false;
                    }
                    // 2. 检查valid状态是否设置
                    else if (validState == -1) {
                        std::cerr << "编码器模式：未设置valid状态，暂停发送" << std::endl;
                        shouldSend = false;
                    } 
                    // 3. 检查分频触发条件
                    else if (last_trigger_pulse.load() <= last_encoder_trigger) {
                        // 没有新的触发脉冲
                        shouldSend = false;
                    }
                    else {
                        // 获取编码器当前方向（1:正转, -1:反转）
                        int currentDir = direction;

                        // 判断是否允许发送
                        switch(validState) {
                            case 0:  // 正向有效
                                if (currentDir != 1) {
                                    shouldSend = false;
                                    std::cerr << "编码器方向非正向（当前：" << currentDir << "），暂停发送" << std::endl;
                                }
                                break;
                            case 1:  // 反向有效
                                if (currentDir != -1) {
                                    shouldSend = false;
                                    std::cerr << "编码器方向非反向（当前：" << currentDir << "），暂停发送" << std::endl;
                                }
                                break;
                            case 2:  // 正反都有效
                                shouldSend = true;
                                break;
                            default:
                                shouldSend = false;
                                break;
                        }
                    }
                }
                
                if (shouldSend) {
                    // 使用实时采集的数据
                    if (gather1.collect8Channels()) {
                        auto real_time_values = gather1.getRawValues();
                        int real_time_sum = 0;
                        for (int val : real_time_values) {
                            real_time_sum += val;
                        }
                        
                        // 计算LMA和LF
                        double lma = (air_sum + wire_sum + real_time_sum) / 8.0;  
                        double lf = (air_sum + real_time_sum) / 8.0;
                        double net_length = 0.0;
                        
                        if (isEncoderMode) {
                            long long current_net_pulses = net_pulses.load();
                            // 计算净旋转圈数
                            float net_rotation = (float)current_net_pulses / PULSES_PER_ROTATION;
                            // 计算周长
                            float circumference = DIAMETER_PER_ROTATION * M_PI;
                            // 净检测长度cm，考虑分频系数缩放
                            long long pulse_step = get_pulse_step();
                            net_length = fabs(net_rotation) * circumference * pulse_step;
                            
                            // 更新编码器触发状态
                            last_encoder_trigger = last_trigger_pulse.load();
                        }

                        std::stringstream sensorData;
                        sensorData << "LMA=" << std::fixed << std::setprecision(1) << lma
                                 << " ，LF=" << std::fixed << std::setprecision(1) << lf
                                 << "。净检测长度=" << std::fixed << std::setprecision(2) << (net_length / 100) << "m"
                                 << "。分频系数=" << pulseDivider
                                 << "。数据：" << deviceName <<"\0"<<"\n";
                        std::string dataStr = sensorData.str();
                        if (!dataStr.empty()) {
                            const char* buffer = dataStr.c_str();
                            int sent = send(clientSocket, buffer, dataStr.length(), 0);
                            if (sent <= 0) {
                                std::cerr << "发送失败，连接可能已断开" << std::endl;
                                sending = false;
                                close(clientSocket);
                                break;
                            } else {
                                std::cout << "air_sum=" << air_sum<<"\t";
                                std::cout << "wire_sum=" << wire_sum<<"\t";
                                std::cout << "real_time_sum=" << real_time_sum<<"\n";
                                std::cout << "分频系数=" << pulseDivider << "\n";
                                std::cout << "已发送传感器数据：" << dataStr;
                            
                                    std::lock_guard<std::mutex> lock(freq_mutex); // 确保线程安全
                                    data_group_count++; // 累加数据组计数

                                    // 计算距离统计起始时间的耗时（秒）
                                    auto now = std::chrono::steady_clock::now();
                                    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - freq_start_time).count();

                                    // 每1秒计算并打印一次频率
                                    if (elapsed >= 1) {
                                        double frequency = data_group_count / (double)elapsed; // 频率 = 组数 / 秒数
                                        std::cout << "=== 数据组频率：" << std::fixed << std::setprecision(2) << frequency << " Hz ===" << std::endl;

                                        // 重置统计（下一秒重新计数）
                                        freq_start_time = now;
                                        data_group_count = 0;
                                    }

                                
                            }
                        }
                    } else {
                        std::cerr << "数据采集失败" << std::endl;
                    }
                }
            } else {
                // 设置休息时间
                int sleep_us = send_interval_us - elapsed;
                if (sleep_us > 0) {
                    std::this_thread::sleep_for(std::chrono::microseconds(sleep_us));
                }
            }
        } else {
            // 没有发送任务时休眠，避免占用CPU
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    
    std::cout << "Send thread ended for client " << clientSocket << std::endl;
    closeSocketSafely(clientSocket); 
    //close(clientSocket);
}

bool TCPServer::isValidIpv4(const std::string& ip) {
    if (ip.empty() || ip.length() < 7 || ip.length() > 15) {
        return false;
    }
    
    int dots = 0;
    std::string segment;
    std::stringstream ss(ip);
    
    while (std::getline(ss, segment, '.')) {
        if (segment.empty() || segment.length() > 3) {
            return false;
        }
        if (!std::all_of(segment.begin(), segment.end(), ::isdigit)) {
            return false;
        }
        int num;
        try {
            num = std::stoi(segment);
        } catch (...) {
            return false;
        }
        if (num < 0 || num > 255) {
            return false;
        }
        dots++;
    }
    return (dots == 4 && ss.eof());
}

void TCPServer::handleClientRecv(int clientSocket) 
{
    std::cout << "Receive thread started for client " << clientSocket << std::endl;
    
    char buffer[1024];
    std::string recvBuffer;  
    while (running) {
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            std::cerr << "客户端断开连接或接收失败" << std::endl;
            break;
        }
        
        buffer[bytesRead] = '\0';
        recvBuffer += buffer;
        std::cout << "收到数据: " << buffer << std::endl;

        size_t pos;
        while ((pos = recvBuffer.find('\n')) != std::string::npos) {
            std::string cmd = recvBuffer.substr(0, pos);
            recvBuffer.erase(0, pos + 1);

            cmd.erase(std::remove(cmd.begin(), cmd.end(), '\r'), cmd.end());
            cmd.erase(std::remove_if(cmd.begin(), cmd.end(), ::isspace), cmd.end());
            if (cmd.empty()) continue;

            std::cout << "处理命令: " << cmd << std::endl;

            // 处理单字符命令
            if (cmd.size() == 1) {
                receive_data(cmd[0]);
            }

            // 处理所有命令
            if (cmd == "A") {
            if (air_calibration_valid) {
                    send(clientSocket, "空气标定成功，可以进行钢丝绳标定", 
                         strlen("空气标定成功，可以进行钢丝绳标定"), 0);
                } else {
                    send(clientSocket, "空气标定检测失败（存在值<=1000）", 
                         strlen("空气标定检测失败（存在值<=1000）"), 0);
                }
            } else if (cmd == "W") {
                if (!air_calibration_valid) {  
                    send(clientSocket, "请先进行空气标定", 
                         strlen("请先进行空气标定"), 0);
                } else if (wire_calibration_valid) {
                    send(clientSocket, "00", 2, 0);
                    send(clientSocket, "钢丝绳标定检测完成", 
                         strlen("钢丝绳标定检测完成"), 0);
                } else {
                    send(clientSocket, "钢丝绳标定检测失败（存在值>=空气标定对应值）", 
                         strlen("钢丝绳标定检测失败（存在值>=空气标定对应值）"), 0);
                }
            } else if (cmd == "C") {
                if (!air_calibration_valid || !wire_calibration_valid) {
                    send(clientSocket, "请先完成有效的空气标定和钢丝绳标定", 
                         strlen("请先完成有效的空气标定和钢丝绳标定"), 0);
                } else {
                    send(clientSocket, "可以进行下一步D命令读取信息", 
                         strlen("可以进行下一步D命令读取信息"), 0);
                }
            } else if (cmd == "D") {
                send(clientSocket, "采集板自身信息", 
                     strlen("采集板自身信息"), 0);
            } else if (cmd == "R") {
                sending = true;
                last_send_time = std::chrono::steady_clock::now(); // 重置发送计时
                send(clientSocket, "开始发送数据", 
                     strlen("开始发送数据"), 0);
            } else if (cmd == "P") {
                sending = false;
                std::string response = "停止发送数据。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd == "valid0") {
                validState = 0;  
                std::string response = "正向有效。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd == "valid1") {
                validState = 1;  
                std::string response = "反向有效。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd == "valid2") {
                validState = 2;  
                std::string response = "正反有效。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd == "Time_mode_detection") {
                isEncoderMode = false;  
                std::string response = "时域检测模式。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd == "encoder_mode_detection") {
                isEncoderMode = true;  
                std::string response = "编码器检测模式。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
            } else if (cmd.substr(0, 1) == "S") {
                std::string numStr = cmd.substr(1);
                try {
                    uint32_t sampleRate = std::stoul(numStr);
                    if (sampleRate < 1 || sampleRate > 10000) {
                        std::string response = "采样率超出范围（1~10000次/秒）。数据：" + deviceName;
                        send(clientSocket, response.c_str(), response.length(), 0);
                    } else {
                        // 计算对应的微秒间隔
                        uint32_t interval = 1000000 / sampleRate;
                        
                        // 设置AD7606采集间隔和TCP发送间隔
                        gather1.setSamplingIntervalUs(interval);
                        send_interval_us = interval;
                        
                        std::stringstream respStream;
                        respStream << "采样率已设置为" << sampleRate << "次/秒。数据：" << deviceName;
                        std::string response = respStream.str();
                        send(clientSocket, response.c_str(), response.length(), 0);
                        
                        std::cout << "采样率设置为: " << sampleRate << "Hz, 间隔: " 
                                  << interval << "us" << std::endl;
                    }
                } catch (...) {
                    std::string response = "采样率命令格式错误（应为S+数字，如S100表示每秒100次）。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0);
                }
            } else if (cmd.substr(0, 1) == "N") {
                std::string paramStr = cmd.substr(1);
                std::vector<std::string> params;
                std::stringstream ss(paramStr);
                std::string param;
                while (std::getline(ss, param, ',')) {
                    params.push_back(param);
                }
                
                if (params.size() != 4) {
                    std::string response = "IP命令格式错误（应为N<ip>,<interface>,<subnetMask>,<gateway>）。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0);
                    continue;
                }
                
                std::string ip = params[0];
                std::string interface = params[1];
                std::string subnetMask = params[2];
                std::string gateway = params[3];
                
                bool isValid = true;
                std::string errMsg;
                
                if (!isValidIpv4(ip)) {
                    isValid = false;
                    errMsg = "IP地址格式错误（应为IPv4格式，如192.168.1.1）";
                } else if (!isValidIpv4(subnetMask)) {
                    isValid = false;
                    errMsg = "子网掩码格式错误（应为IPv4格式，如255.255.255.0）";
                } else if (!isValidIpv4(gateway)) {
                    isValid = false;
                    errMsg = "网关格式错误（应为IPv4格式，如192.168.1.1）";
                } else if (interface.empty() || interface.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos) {
                    isValid = false;
                    errMsg = "网络接口名格式错误（只能包含小写字母、数字和下划线）";
                }
                
                if (!isValid) {
                    std::string response = errMsg + "。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0);
                    continue;
                }
                
                bool setSuccess = setIpAddress(ip, interface, subnetMask, gateway);
                
                if (setSuccess) {
                    std::string response = "网络设置已更新: IP=" + ip + ", 接口=" + interface + 
                                     ", 子网掩码=" + subnetMask + ", 网关=" + gateway + 
                                     "，设备将重启。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0);
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    running = false;
                    close(clientSocket);
                    return;
                } else {
                    std::string response = "网络设置失败。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0);
                }
            } else if (cmd.substr(0, 1) == "K") {
                std::string numStr = cmd.substr(1);
                try {
                    int divider = std::stoi(numStr);
                    if (divider >= 1) {
                        pulseDivider = divider;
                        // 设置编码器模块的分频系数
                        set_pulse_divider(divider);
                        std::string response = "分频系数已设置为" + numStr + "。数据：" + deviceName;
                        send(clientSocket, response.c_str(), response.length(), 0); 
                        std::cout << "分频系数设置为: " << divider << std::endl;
                    } else {
                        std::string response = "分频系数必须≥1。数据：" + deviceName;
                        send(clientSocket, response.c_str(), response.length(), 0); 
                    }
                } catch (...) {
                    std::string response = "分频命令格式错误（应为K+数字，如K2）。数据：" + deviceName;
                    send(clientSocket, response.c_str(), response.length(), 0); 
                }
            } else {
                std::string response = "未知命令。数据：" + deviceName;
                send(clientSocket, response.c_str(), response.length(), 0);
                std::cout << "未知命令: " << cmd << std::endl;
            }
        }
        memset(buffer, 0, sizeof(buffer)); 
    }
    
    std::cout << "Receive thread ended for client " << clientSocket << std::endl;
    closeSocketSafely(clientSocket);
    //close(clientSocket);
}

bool TCPServer::setIpAddress(const std::string& ip, const std::string& interface, 
                            const std::string& subnetMask, const std::string& gateway) {
    std::string tempCmd = "ifconfig " + interface + " " + ip + " netmask " + subnetMask;
    int tempResult = system(tempCmd.c_str());
    if (tempResult != 0) {
        std::cerr << "临时设置IP失败: " << tempCmd << std::endl;
        return false;
    }
    
    // 清除原有网关
    std::string delGatewayCmd = "route del default gw " + gateway + " " + interface;
    system(delGatewayCmd.c_str());  // 即使失败也继续
    
    // 设置网关
    std::string setGatewayCmd = "route add default gw " + gateway + " " + interface;
    int gatewayResult = system(setGatewayCmd.c_str());
    if (gatewayResult != 0) {
        std::cerr << "设置网关失败: " << setGatewayCmd << std::endl;
        // 网关设置失败仍返回true（IP已生效，网关可手动调整）
        // return false; 
    }
    
    // 写入配置文件
    const std::string configFile = "/etc/network/interfaces";  
    std::string configContent = 
        "auto " + interface + "\n"
        "iface " + interface + " inet static\n"
        "address " + ip + "\n"
        "netmask " + subnetMask + "\n"
        "gateway " + gateway + "\n";
    
    // 写入配置文件
    std::string writeCmd = "echo \"" + configContent + "\" > " + configFile;
    int writeResult = system(writeCmd.c_str());
    if (writeResult != 0) {
        std::cerr << "写入永久配置失败: " << writeCmd << std::endl;
        // 若不需要严格校验，可返回true（至少临时生效）
        // return false;
    }
    
    // 重启网络服务
    system("systemctl restart networking || /etc/init.d/networking restart");
    
    std::cout << "网络配置已更新: IP=" << ip << ", 接口=" << interface 
              << ", 子网掩码=" << subnetMask << ", 网关=" << gateway << std::endl;
    return true;
}

void TCPServer::rebootDevice() {
    std::cout << "准备重启设备..." << std::endl;
    int result = system("reboot");
    if (result != 0) {
        std::cerr << "重启命令执行失败，可能没有足够权限" << std::endl;
    }
}
void TCPServer::closeSocketSafely(int clientSocket) {
    std::lock_guard<std::mutex> lock(socketMutex);
    if (socketClosed.find(clientSocket) == socketClosed.end() || !socketClosed[clientSocket]) {
        close(clientSocket);
        socketClosed[clientSocket] = true;
        std::cout << "Socket " << clientSocket << " 已安全关闭" << std::endl;
    }
}