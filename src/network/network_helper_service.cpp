#include "network_helper_service.h"
#include "tcp_server.h" 
#include <iostream>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>

NetWorkHelperService::NetWorkHelperService() : running(false), tcpServer(7000) {}

NetWorkHelperService::~NetWorkHelperService() {
    stop();
}

void NetWorkHelperService::start() {
    running = true;
    tcpServer.start();
    if (create_udp_broadcast(7000) < 0) {
        std::cerr << "Failed to send UDP broadcast" << std::endl;
    }
    if (!create_udp_server(7000)) {
        std::cerr << "Failed to create UDP server" << std::endl;
    }
    //tcpServer.start();
}

void NetWorkHelperService::stop() 
{
    running = false;
    if (udpSocket > 0) close(udpSocket);
    if (tcpSocket > 0) close(tcpSocket);
}

int NetWorkHelperService::create_udp_broadcast(int port) 
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    int broadcastEnable = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, 
                &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("setsockopt");
        close(sockfd);
        return 1;
    }

    struct sockaddr_in broadcastAddr;
    memset(&broadcastAddr, 0, sizeof(broadcastAddr));
    broadcastAddr.sin_family = AF_INET;
    broadcastAddr.sin_port = htons(port);
    broadcastAddr.sin_addr.s_addr = htonl(INADDR_BROADCAST);

    std::string localIP = getLocalIP();
    if (localIP.empty()) {
        std::cerr << "Failed to get local IP" << std::endl;
        close(sockfd);
        return 1;
    }

    std::string message = "IP：" + localIP + ",数据：" + g_device_name;
    
    while (running) {
        ssize_t sent = sendto(sockfd, message.c_str(), message.size(), 0,
                            (struct sockaddr*)&broadcastAddr, sizeof(broadcastAddr));
        if (sent < 0) {
            perror("sendto");
            break;
        }
        std::cout << "Broadcasted: " << message << std::endl;
        
        sleep(5); // 每5秒广播一次
    }

    close(sockfd);

    return 0;
}

bool NetWorkHelperService::create_udp_server(int port) 
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (-1 == sockfd)
    {
        LOG(INFO) << "udp socket() error" << std::endl;
        return false;
    }

    struct sockaddr_in serveraddr, clientaddr;
    socklen_t len = sizeof(struct sockaddr_in);

    memset(&serveraddr, 0, len); // 不建议使用bzero，因为memset跨平台
    memset(&clientaddr, 0, len);
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(port);
    serveraddr.sin_addr.s_addr = htonl(INADDR_ANY); // 可以收到来自任何ip的消息

    if (-1 == bind(sockfd, (struct sockaddr*)&serveraddr, len))
    {
        LOG(INFO) << "bind() error" << std::endl;
        close(sockfd);
        return false;
    }

    LOG(INFO) << "udp port== "<<port<<" scoket start sucess,wait recv data ..." << std::endl;

    const int buf_len = 100;
    unsigned char recv_buf[buf_len] = { 0 };
    char send_buf[buf_len] = { 0 };
    while (running)
    {
        memset(recv_buf, 0, buf_len);
        if (-1 == recvfrom(sockfd, recv_buf, buf_len, 0, (struct sockaddr*)&clientaddr, &len))
        {
            LOG(INFO) << "recvfrom() error" << std::endl;
            close(sockfd);
            return false;
        }
        LOG(INFO) << "client ip: " << inet_ntoa(clientaddr.sin_addr) << std::endl;
        LOG(INFO) << "client port: " << ntohs(clientaddr.sin_port) << std::endl;
        
        if (0xA1 == recv_buf[0])
        {
            strcpy(send_buf, "haoguanjia server");
            if (-1 == sendto(sockfd, send_buf, buf_len, 0, (struct sockaddr*)&clientaddr, len))
            {
                LOG(INFO) << "sendto() error" << std::endl;
            }
        }

        if (0xA2 == recv_buf[0])
        {
            LOG(INFO) << "modify server ip cmd" << std::endl;
            set_local_ip(recv_buf);
        }
    }

    close(sockfd);
    
    return false;
}

bool NetWorkHelperService::create_tcp_server(int port) 
{
    tcpSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (tcpSocket < 0) {
        perror("socket");
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(tcpSocket, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(tcpSocket);
        return false;
    }

    if (listen(tcpSocket, 5) < 0) {
        perror("listen");
        close(tcpSocket);
        return false;
    }

    
    return true;
}

void NetWorkHelperService::do_run() {
    create_udp_broadcast(g_net_helper_udp_port);
}