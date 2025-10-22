#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include "easylogging++.h"
#include "network_helper_service.h"
#include "global_var.h"
#include <signal.h>
#include "AD7606App.h"
#include "protocol/Encoder.h"
#include <pthread.h>
#include <sched.h>

INITIALIZE_EASYLOGGINGPP

#define IIO_DEV "/dev/iio:device0"
#define BUF_LEN 32

std::string g_system_user_password = "";
int    g_net_helper_udp_port  = 7000;
std::string g_device_name = "JDSC0001";

int main(int argc, char** argv)
{  
    signal(SIGINT, sigint_handler);
    //加载配置
    std::string str_file_path="RobotHelperConfig.conf";
    g_system_user_password =  get_configfile_string("GlobalConfig","UserPassWord",str_file_path);
    g_net_helper_udp_port =  get_configfile_int("NetWorkSetConfig","UdpPort",str_file_path);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    el::Loggers::addFlag(el::LoggingFlag::StrictLogFileSizeCheck);
    el::Configurations conf("../config/my_log.conf");
    el::Loggers::reconfigureAllLoggers(conf);


   if (gpiod_init() != 0) {
        LOG(ERROR) << "编码器初始化失败，程序退出";
        return -1;
    }
    std::thread encoder_thread(encoder_event_loop);
    pthread_t encoder_pthread = encoder_thread.native_handle();

    // 设置实时优先级（SCHED_FIFO策略，优先级99为最高）
    struct sched_param param;
    param.sched_priority = 99;  //设置为最高优先级
    if (pthread_setschedparam(encoder_pthread, SCHED_FIFO, &param) != 0) {
        perror("设置编码器线程优先级失败");
        // 若失败，至少确保优先级高于AD线程
        param.sched_priority = 50;
        pthread_setschedparam(encoder_pthread, SCHED_RR, &param);
    }
    encoder_thread.detach();


    NetWorkHelperService *p_net_helper = new NetWorkHelperService();
    p_net_helper->start();

     AD7606App *gather = new AD7606App();
     gather->start();

    while(true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    p_net_helper->stop();
    p_net_helper->join();
    delete p_net_helper;

    return 0;
}