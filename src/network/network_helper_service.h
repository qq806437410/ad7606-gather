#ifndef Net_Auto_Check_HPP
#define Net_Auto_Check_HPP

#include <arpa/inet.h>
#include <string>

#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>

#include <ifaddrs.h>
#include <netdb.h>

#include "get_config_file.h"
#include "global_var.h"
#include "json.hpp"
#include "easylogging++.h"
#include "simple_thread.h"
#include "tcp_server.h"

static std::string getLocalIP() 
{
    std::string ip;
    struct ifaddrs *ifaddr, *ifa;
    
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return "";
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET)
            continue;

        struct sockaddr_in *sa = (struct sockaddr_in *)ifa->ifa_addr;
        char addr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(sa->sin_addr), addr, INET_ADDRSTRLEN);
        
        if (strcmp(addr, "127.0.0.1") != 0) {
            ip = addr;
            break;
        }
    }

    freeifaddrs(ifaddr);
    return ip;
}
 
//检测系统是否联网状态
static bool checkNet()
{
    try{
        std::vector<std::string> v;
        std::array<char, 128> buffer;
 
        std::unique_ptr<FILE, decltype(&pclose)> pipe(popen("ping www.baidu.com -c 2 -w 2 ", "r"), pclose);
 
        if (!pipe) {
            throw std::runtime_error("popen() failed!");
        }
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            std::cout<<"qqq: "<<buffer.data()<<std::endl;
            v.push_back(buffer.data());
        }
 
        //读取倒数第二行 2 packets transmitted, 2 received, 0% packet loss, time 1001ms
        if (v.size() > 1)
        {
            std::string data = v[v.size()-2];
            std::cout<<"1qqq data: "<<data<<std::endl;
            int iPos = data.find("received,");
            if (iPos != -1 )
            {
                data = data.substr(iPos-3,3);//截取字符串返回packet loss
                std::cout<<"qqq data: "<<data<<std::endl;
                int  n = atoi(data.c_str());
                std::cout<<"qqq n: "<<n<<std::endl;
 
                if(n == 0)
                    return true;
                else
                    return false ;
 
            }else{
                int iPos2 = data.find("已接收");
                if (iPos2 != -1 )
                {
                    data = data.substr(iPos+10,3);//截取字符串返回packet loss
                    std::cout<<"2qqq data: "<<data<<std::endl;
                    int  n = atoi(data.c_str());
                    std::cout<<"2qqq n: "<<n<<std::endl;
 
                    if(n == 0)
                        return true;
                    else
                        return false ;
                }
            }
 
        }else{
            return true;
        }
 
    }catch (const std::exception& e){
        std::cout<<e.what()<<std::endl;
        LOG(INFO) << "1.checkNet() 判断是否有网络 error";
    }
 
    return false ;
}

//修改IP地址
static bool set_local_ip(unsigned char data[100])
{   
    std::string str_file_path="RobotHelperConfig.conf";
    std::string str_iface_name = get_configfile_string("NetWorkSetConfig","IfaceName",str_file_path);
    std::string  str_iface_Path = get_configfile_string("NetWorkSetConfig","InterfacesPath",str_file_path);

    std::string str_interface_lo_conf1 = "auto lo\n";
    std::string str_interface_lo_conf2 = "iface lo inet loopback\n\n";

    std::string str_interface_xxx_conf1 = "auto "+str_iface_name+"\n";
    std::string str_interface_xxx_conf2 = "iface "+str_iface_name+" inet static\n\n";
    std::string str_netmask ="netmask 255.255.255.0";

    std::string  str_ip_addr = "address " + std::to_string(data[1])+"."+std::to_string(data[2])+"."+std::to_string(data[3])+"."+std::to_string(data[4])+"\n";
    std::string  str_gateway = "gateway "+std::to_string(data[1])+"."+std::to_string(data[2])+"."+std::to_string(data[3])+".1"+"\n";

    LOG(INFO)<< "set local ip is: "<< str_ip_addr;
    
    //更改权限
    std::string str_cmd = "echo '" + g_system_user_password + "'|sudo -S chmod 777 " + str_iface_Path;
    int n_ret = system(str_cmd.c_str());

    LOG(INFO)<< "system cmd is: "<< str_cmd;

    std::fstream config_file; //配置文件变量
    config_file.open(str_iface_Path, std::ios::in|std::ios::out|std::ios::binary);

    if (config_file.is_open()== false)
    {  
       LOG(INFO)<<"load interfaces config file failed == "<<str_iface_Path;
       return false;
    }

    config_file.write(str_interface_lo_conf1.c_str(),str_interface_lo_conf1.size());
    config_file.write(str_interface_lo_conf2.c_str(),str_interface_lo_conf2.size());
    config_file.write(str_interface_xxx_conf1.c_str(),str_interface_xxx_conf1.size());
    config_file.write(str_interface_xxx_conf2.c_str(),str_interface_xxx_conf2.size());
    config_file.write(str_ip_addr.c_str(),str_ip_addr.size());
    config_file.write(str_gateway.c_str(),str_gateway.size());
    config_file.write(str_netmask.c_str(),str_netmask.size());
    config_file.close();
    
    //写入完成还原权限
    str_cmd = "echo '" + g_system_user_password + "'|sudo -S chmod 755 " + str_iface_Path;
    n_ret = system(str_cmd.c_str());

    LOG(INFO)<<"net config write sucess";
    
    return true;
}


static int set_ip_netmask(const char *name, const char *ip_addr, const char *ip_netmask)
{
    int sock;
    struct ifreq ifr;
    in_addr_t in_addr;
    struct sockaddr_in sin;
    char ip[32] = {0};
    int ret;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) 
    {
        LOG(INFO)<< "socket";
        return -1;
    }

    memset(&ifr, 0, sizeof(struct ifreq));
    memset(&sin, 0, sizeof(struct sockaddr_in));

    sprintf(ifr.ifr_name, "%s", name);

    sin.sin_family = AF_INET;
    sin.sin_port = 0;
    sin.sin_addr.s_addr = inet_addr(ip_addr);
    memcpy(&(ifr.ifr_addr), &sin, sizeof(struct sockaddr));
    ret = ioctl(sock, SIOCSIFADDR, (caddr_t)&ifr, sizeof(struct ifreq));
    if (ret != 0) 
    {
        LOG(INFO)<< "ioctl ip";
        return -1;
    }

    sin.sin_family = AF_INET;
    sin.sin_port = 0;
    sin.sin_addr.s_addr = inet_addr(ip_netmask);
    memcpy(&(ifr.ifr_addr), &sin, sizeof(struct sockaddr));
    ret = ioctl(sock, SIOCSIFNETMASK, (caddr_t)&ifr, sizeof(struct ifreq));

    if (ret != 0) 
    {
        LOG(INFO)<< "ioctl netmask";
        return -1;
    }

    return 0;
}

#define BUFFER_LENGTH		1024
#define EPOLL_SIZE			1024

class NetWorkHelperService : public SimpleThread
{
private:
    bool running;
    int udpSocket;
    int tcpSocket;
    TCPServer tcpServer;

public:
    NetWorkHelperService();
    ~NetWorkHelperService();

    void start();
    void stop();
    virtual void do_run();

private:
    int create_udp_broadcast(int port);
    bool create_udp_server(int port);
    bool create_tcp_server(int port);
};

#endif 