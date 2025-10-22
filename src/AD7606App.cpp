#include "AD7606App.h"
#include "network/tcp_server.h"
#include <sys/ioctl.h>
#include <unistd.h>
#include <fcntl.h>    // 包含O_RDWR等文件控制标志
#include <sys/stat.h> // 文件状态相关

#include <fstream>
#include <iostream>
#include <algorithm>

#define IIO_DEV "/dev/iio:device1"

#include <linux/spi/spi.h>
#include <linux/gpio.h>


#include <chrono>
#include <thread>
#include <array>

bool run_status=false;
void gpio_export(int pin) {
    std::ofstream("/sys/class/gpio/export") << pin;
}

void gpio_set_value(int pin, int value) {
    std::ofstream("/sys/class/gpio/gpio" + std::to_string(pin) + "/value") << value;
}


AD7606App::AD7606App()
{
    sampling_interval_us = 10000;//默认10ms一次   1秒共100次
    raw_values.reserve(8); // 预留8个元素空间
    for (int i = 0; i < 8; ++i) {
        std::string raw_path = "/sys/bus/iio/devices/iio:device0/in_voltage" + std::to_string(i) + "_raw";
        ad_files[i].open(raw_path);
        if (!ad_files[i].is_open()) {
            std::cerr << "错误：通道" << i << "的ADC文件打开失败" << std::endl;
        }
    }
    // gpio_export(19);
    // gpio_set_value(19,1);
    // std::this_thread::sleep_for(std::chrono::milliseconds(10));
    // gpio_set_value(19,0);

    // gpio_export(114);
    // gpio_set_value(114,1);
    // std::this_thread::sleep_for(std::chrono::milliseconds(20));
    // gpio_set_value(114,0);

    //  std::this_thread::sleep_for(std::chrono::milliseconds(20));

}

AD7606App::~AD7606App() {
    for (auto& file : ad_files) {
        if (file.is_open()) {
            file.close();
        }
    }
}

float AD7606App::get_adc_scale(int c)
{
    std::string scale_path = "/sys/bus/iio/devices/iio:device0/in_voltage" + std::to_string(c) + "_scale";

    // 读取比例系数（单位：mV/LSB）
    std::ifstream scale_file(scale_path);
    if (!scale_file.is_open()) {
        std::cerr << "警告：未找到比例参数，使用默认值1800mV" << std::endl;
        scale_file.close();
        return 0;
    }
    float scale;
    scale_file >> scale;
    scale_file.close();

    return scale;
}

// int AD7606App::get_adc_value(int c) 
// {
//     // 构造通道路径
//     std::string raw_path = "/sys/bus/iio/devices/iio:device0/in_voltage" + std::to_string(c) + "_raw";
    
//     // 读取原始值
//     std::ifstream raw_file(raw_path);
//     if (!raw_file.is_open()) {
//         std::cerr << "错误：无法打开ADC原始值文件" << std::endl;
//         return 0;
//     }
    
//     uint32_t raw_value;
//     raw_file >> raw_value;
//     if (raw_file.fail()) 
//     {

//         if (raw_file.eof()) {
//             std::cerr << "警告：文件为空" << std::endl;
//         } else {
//             std::cerr << "错误：数据读取失败（代码:" << raw_file.rdstate() << "）" << std::endl;
//         }

//         raw_file.clear();
//     } 
//     else 
//     {
//         // 计算实际电压（单位：V）
//         // std::cout << "通道" << c << "原始值: " << raw_value << std::endl;
//         // return raw_value;
//         output_cache.push_back("通道" + std::to_string(c) + "原始值: " + std::to_string(raw_value));
//         return raw_value;
//     }

//     return 0;
// }
int AD7606App::get_adc_value(int c) {
    if (c < 0 || c >= 8) {  // 检查通道合法性
        std::cerr << "错误：通道" << c << "超出范围（0-7）" << std::endl;
        return 0;
    }

    std::lock_guard<std::mutex> lock(mtx);  // 确保线程安全
    if (!ad_files[c].is_open()) {
        std::cerr << "错误：通道" << c << "的ADC文件未打开" << std::endl;
        return 0;
    }

    // 重置文件流状态并读取
    ad_files[c].clear();
    ad_files[c].seekg(0);
    uint32_t raw_value;
    ad_files[c] >> raw_value;

    if (ad_files[c].fail()) {
        std::cerr << "通道" << c << "读取失败" << std::endl;
        return 0;
    }

    output_cache.push_back("通道" + std::to_string(c) + "原始值: " + std::to_string(raw_value));
    return raw_value;
}

bool AD7606App::collect8Channels() {
    // raw_values.clear();
    // for (int i = 0; i < 8; ++i) {
    //     int val = get_adc_value(i);
    //     raw_values.push_back(val);
    //     std::this_thread::sleep_for(std::chrono::milliseconds(50));
    // }
    // return raw_values.size() == 8; // 确认采集到8路数据
    auto start = std::chrono::steady_clock::now();
    raw_values.clear();
    output_cache.clear();  // 清空上次缓存


    for (int i = 0; i < 8; ++i) {
        int val = get_adc_value(i);
        raw_values.push_back(val);
        //std::this_thread::sleep_for(std::chrono::milliseconds(50));
        //std::this_thread::sleep_for(std::chrono::microseconds(10000));  // 10ms = 10000μs
    }


    bool is_success = (raw_values.size() == 8);  // 判断是否采集成功


    if (is_success) {
        // 采集成功，输出所有缓存的通道信息
        // for (const auto& msg : output_cache) {
        //     std::cout << msg << std::endl;
        // }
    } 
    // 采集失败时，不输出，缓存会被下次调用清空
    auto end = std::chrono::steady_clock::now();
    auto cost = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    std::cout << "采集8通道耗时: " << cost << "μs" << std::endl;
    return is_success;


}

void AD7606App::do_run() {
    run_status = true;

    while (run_status) {
        auto start = std::chrono::steady_clock::now();

        // 使用成员变量 ad_files 进行采集（已在构造函数中打开）
        for (int i = 0; i < 8; ++i) {
            std::lock_guard<std::mutex> lock(mtx);  // 线程安全
            if (!ad_files[i].is_open()) continue;
            
            ad_files[i].clear();
            ad_files[i].seekg(0);
            uint32_t raw_value;
            ad_files[i] >> raw_value;
            double voltage = raw_value / 3276.8;
            printf("Channel-v_%d_=%.2f vv\n", i, voltage);
        }

        // 动态计算休眠时间
        auto end = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
        int sleep_us = sampling_interval_us - elapsed;
        if (sleep_us > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(sleep_us));
        }
    }
}
// void AD7606App::do_run()
// {
//     float scale_0 = get_adc_scale(0);
//     float scale_1 = get_adc_scale(1);
//     float scale_2 = get_adc_scale(2);
//     while (this->run_status)
//     {
//        // get_adc_value(0);
//         // get_adc_value(1);

//         for(int i=0;i<=7;i++){
//             int raw_value = get_adc_value(i);  
//             //double voltage = raw_value * scale_2 / 1000;
//             double voltage =raw_value/3276.8;
//             printf("Channel-v_%d_=%.2f vv\n", i,voltage);  
        
//             // double Vsense = raw_value * scale_2 * 3.3 / 4095; 
//             // double temperate = voltage / 4.3 + 25;               
//             // printf("Channel-temp Vsense==%2.f, %.2f 度\n", Vsense, temperate);
//             //std::this_thread::sleep_for(std::chrono::microseconds(10000));  // 10ms = 10000μs
//             std::lock_guard<std::mutex> lock(mtx);
//             std::this_thread::sleep_for(std::chrono::microseconds(sampling_interval_us));


//             /*
//         double voltage = get_adc_value(i)*scale_2/1000;
//         //double temperate = ( voltage) / 0.0046 + 25;               
//         printf("Channel-v %.2f vv\n",(voltage));  

//         double Vsense = get_adc_value(i)*scale_2*3.3 / 4095;
//         double   temperate = ( voltage) / 4.3 + 25;                // 计算温度
//       // =  (25 - Vsense) / 4.6 + 25;   
//         printf("Channel-temp Vsense==%2.f, %.2f 度\n",Vsense,(temperate));
//         //tcp_server.handleClientSend();
//         std::this_thread::sleep_for(std::chrono::milliseconds(100));

//         */
//         }///单次读取共消耗8ms
//         //std::this_thread::sleep_for(std::chrono::milliseconds(100));
//         std::this_thread::sleep_for(std::chrono::microseconds(50000));
//     }
// }
void AD7606App::stop(){
    std::cout<<"停止命令发出\n";
    run_status = false;
}