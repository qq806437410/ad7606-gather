// receive.cpp
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <thread>
#include <atomic>
#include "AD7606App.h"
#include "receive.h"

AD7606App gather1;
std::thread gather1_thread;
bool receive_scan = false;
bool receive_read = false;

// 标定状态定义
bool air_calibration_valid = false;
bool wire_calibration_valid = false;
std::vector<int> air_calibration_values(8);
std::vector<int> wire_calibration_values(8);
int air_sum = 0;
int wire_sum = 0;

// 标定数据检查函数
bool checkAirCalibration() {
    for (int i = 0; i < 8; ++i) {
        int val = air_calibration_values[i];
        if (val <= 1) {  // 空气标定
            std::cerr << "空气标定" << i << "值(" << val << ")小于等于1，标定失败" << std::endl;
            return false;
        }
    }
    return true;
}

bool checkWireCalibration() {

    for (int i = 0; i < 8; ++i) {
        int val = wire_calibration_values[i];
    }
    if (air_sum <= wire_sum) {
        std::cerr << "钢丝绳总和" << wire_sum << "大于等于空气标定总和(" 
                  << air_sum << ")，标定失败" << std::endl;
        return false;
    }
    return true;
}

// 标定数据生成函数
bool generateAirCalibration() {
    if (!gather1.collect8Channels()) {
        std::cerr << "空气标定：采集8路数据失败" << std::endl;
        return false;
    }

    air_calibration_values = gather1.getRawValues();
    air_sum = 0;

    for (int i = 0; i < 8; ++i) {
        int val = air_calibration_values[i];
        air_sum += val;
        std::cout << "空气标定" << i << "值: " << val << std::endl;
    }
    return true; 
}

bool generateWireCalibration() {
    if (!gather1.collect8Channels()) {
        std::cerr << "钢丝绳标定：采集8路数据失败" << std::endl;
        return false;
    }

    wire_calibration_values = gather1.getRawValues();
    wire_sum = 0;

    for (int i = 0; i < 8; ++i) {
        int val = wire_calibration_values[i];
        wire_sum += val;
        std::cout << "钢丝绳标定" << i << "值: " << val << std::endl;
    }
    return true;
}

void receive_data(char command) {
    switch (command) {
        case 'A': {
            std::cout << "收到空气标定命令(A)" << std::endl;
            if (generateAirCalibration()) {
                air_calibration_valid = checkAirCalibration();  
                if (air_calibration_valid) {
                    std::cout << "空气标定成功，总和: " << air_sum << std::endl;
                } else {
                    std::cerr << "空气标定失败" << std::endl;
                }
            } else {
                air_calibration_valid = false;
                std::cerr << "空气标定数据采集失败" << std::endl;
            }
            break;
        }
        case 'W': {
            std::cout << "收到钢丝绳标定命令(W)" << std::endl;
            if (!air_calibration_valid) {
                std::cerr << "钢丝绳标定：请先完成有效的空气标定" << std::endl;
                wire_calibration_valid = false;
                break;
            }
            
            if (generateWireCalibration()) {
                wire_calibration_valid = checkWireCalibration();  
                if (wire_calibration_valid) {
                    std::cout << "钢丝绳标定成功，总和: " << wire_sum << std::endl;
                } else {
                    std::cerr << "钢丝绳标定失败" << std::endl;
                }
            } else {
                wire_calibration_valid = false;
                std::cerr << "钢丝绳标定数据采集失败" << std::endl;
            }
            break;
        }
        case 'C':
            std::cout << "收到查询命令(C)" << std::endl;
            receive_scan = true;
            if (receive_scan) {
                receive_data('D');
            }
            break;
        case 'D':
            std::cout << "收到读取信息命令(D)" << std::endl;
            receive_read = true;
            if (receive_read) {
                receive_data('R');
            }
            break;
        case 'R':
            std::cout << "收到开始检测命令(R)" << std::endl;
            gather1.run_status = true;
            // if (!gather1_thread.joinable()) {
            //     gather1_thread = std::thread(&AD7606App::do_run, &gather1);
            // }
            break;
        case 'P':
            std::cout << "收到停止检测命令(P)" << std::endl;
            gather1.run_status = false;
            if (gather1_thread.joinable()) {
                gather1_thread.join();
            }
            gather1.stop();
            break;
        default:
            std::cout << "未知命令: " << command << std::endl;
            break;
    }
}