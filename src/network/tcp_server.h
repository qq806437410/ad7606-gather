#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <thread>
#include <vector>
#include <functional>
#include <random>
#include <string>
#include <algorithm>
#include <cctype>
#include <sys/reboot.h>
#include <unistd.h>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <chrono>

class TCPServer 
{
public:
    TCPServer(int port);
    ~TCPServer();
    void start();
    void stop();
    bool setIpAddress(const std::string& ip, const std::string& interface, 
                 const std::string& subnetMask, const std::string& gateway);
    void rebootDevice();
    bool isValidIpv4(const std::string& ip);
    const std::string deviceName = "JDSC0001";

private:
    void handleClientRecv(int clientSocket);
    void handleClientSend(int clientSocket);
    void acceptConnections();

    int serverSocket;
    int port;
    bool running;
    bool sending;  
    std::vector<std::thread> clientThreads;
    double advalue;
    int validState;
    bool isEncoderMode;
    std::string recvBuffer;
    
    // 添加发送间隔控制
    uint32_t send_interval_us = 10000; // 默认10ms (100Hz)
    std::chrono::steady_clock::time_point last_send_time;
    int pulseDivider = 1;//分频系数。默认1
    /*分频系数”为“编码器检测”时使用，表示脉冲触发采样的间隔数。
    为1时，表示每个脉冲都触发采样，为2时，表示隔1个脉冲触发一次采样。
    注:当分频系数设置不为1时，需等比例缩放采样步长。
    比如,分频系数为1时,采样步长为 1.0,则分频系数为2时，采样步长为2.0*/

    long long last_encoder_trigger = 0;  // 上次编码器触发采样的脉冲数
    std::unordered_map<int, bool> socketClosed;  // 记录 socket 是否已关闭
    std::mutex socketMutex;                      // 保护 socket 状态操作的线程安全
    void closeSocketSafely(int clientSocket);



    std::chrono::steady_clock::time_point freq_start_time; // 频率统计起始时间
    uint32_t data_group_count = 0;                        // 数据组计数
    std::mutex freq_mutex;                                // 线程安全锁
};

#endif