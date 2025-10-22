#include "network_helper_service.h"

NetWorkHelperService::NetWorkHelperService() {}
NetWorkHelperService::~NetWorkHelperService() {}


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
    broadcastAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    std::string localIP = getLocalIP();
    if (localIP.empty()) {
        std::cerr << "Failed to get local IP" << std::endl;
        close(sockfd);
        return 1;
    }

    std::string message = "IP:" + localIP + ",NAME:" + g_device_name;
    
    while (true) {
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
    if(-1 == sockfd)
    {
        LOG(INFO) << "udp socket() error" << endl;
        return false;
    }

    struct sockaddr_in serveraddr, clientaddr;
    socklen_t len = sizeof(struct sockaddr_in);

    memset(&serveraddr, 0, len); // 不建议使用bzero，因为memset跨平台
    memset(&clientaddr, 0, len);
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_port = htons(port);
    // serveraddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serveraddr.sin_addr.s_addr = htonl(INADDR_ANY); // 可以收到来自任何ip的消息

    if(-1 == bind(sockfd, (struct sockaddr*)&serveraddr, len))
    {
        LOG(INFO) << "bind() error" << endl;
        close(sockfd);
        return false;
    }

    LOG(INFO) << "udp port== "<<port<<" scoket start sucess,wait recv data ..." << endl;

    const int buf_len = 100;
    unsigned char recv_buf[buf_len] = { 0 };
        char send_buf[buf_len] = { 0 };
    while(1)
    {
        memset(recv_buf, 0, buf_len);
        if(-1 == recvfrom(sockfd, recv_buf, buf_len, 0, (struct sockaddr*)&clientaddr, &len))
        {
            LOG(INFO) << "recvfrom() error" << endl;
            close(sockfd);
            return false;
        }
        LOG(INFO) << "client ip: " << inet_ntoa(clientaddr.sin_addr) << endl;
        LOG(INFO) << "client port: " << ntohs(clientaddr.sin_port) << endl;
        
        if(0xA1 == recv_buf[0])
        {
            strcpy(send_buf, "haoguanjia server");
            if(-1 == sendto(sockfd, send_buf, buf_len, 0, (struct sockaddr*)&clientaddr, len))
            {
                LOG(INFO) << "sendto() error" << endl;
            }
        }

        if(0xA2 == recv_buf[0])
        {
            LOG(INFO) << "modify server ip cmd" << endl;
            set_local_ip(recv_buf);
        }
    }

    close(sockfd);
    
    return false;
}

bool NetWorkHelperService::create_tcp_server(int port) 
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(struct sockaddr_in));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(sockfd, (struct sockaddr*)&addr, sizeof(struct sockaddr_in)) < 0) {
            perror("bind");
            return 2;
        }

        if (listen(sockfd, 5) < 0) {
            perror("listen");
            return 3;
        }

        // 创建一个epoll
        int epfd = epoll_create(1);
        struct epoll_event events[EPOLL_SIZE] = {0};

        // 储存epoll监听的IO事件
        struct epoll_event ev;
        ev.events = EPOLLIN;
        ev.data.fd = sockfd;
        // 把socket交给epoll去管理
        epoll_ctl(epfd, EPOLL_CTL_ADD, sockfd, &ev);

        while (1) {
            // epfd: 指定哪一个epoll
            // events: 指定监听事件的容器
            // EPOLL_SIZE: 数组大小
            // -1: 表示只要没有IO事件就不去处理，0表示有时间就去处理
            // 返回处理的IO事件的个数
            int nready = epoll_wait(epfd, events, EPOLL_SIZE, -1);
            if (nready == -1) {
                continue;
            }

            // 依次处理IO事件
            // events容器中会储存两种fd，一种是sockfd，一种是clientfd
            int i = 0;
            for (i = 0; i < nready; i++) {
                // 触发IO事件的是sockfd，要进行accept处理
                if (events[i].data.fd == sockfd) {
                    struct sockaddr_in client_addr;
                    memset(&client_addr, 0, sizeof(struct sockaddr_in));
                    socklen_t client_len = sizeof(client_addr);

                    // 建立连接之后得到新的clientfd
                    int clientfd = accept(sockfd, (struct sockaddr*)&client_addr, &client_len);

                    // 确定事件的触发方式
                    // 水平触发（有数据就触发，可能会触发多次）和边沿触发（检测到状态的改变才会触发）
                    // 这里使用边沿触发
                    ev.events = EPOLLIN | EPOLLET;
                    ev.data.fd = clientfd;
                    // clientfd交给epoll管理
                    epoll_ctl(epfd, EPOLL_CTL_ADD, clientfd, &ev);
                } else {
                    // 触发的是clientfd，要进行读写操作
                    int clientfd = events[i].data.fd;

                    char buffer[BUFFER_LENGTH] = { 0 };
                    int len = recv(clientfd, buffer, BUFFER_LENGTH, 0);
                    if (len < 0) {
                        close(clientfd);
                        ev.events = EPOLLIN | EPOLLET;
                        ev.data.fd = clientfd;
                        // 及时清除IO
                        epoll_ctl(epfd, EPOLL_CTL_DEL, clientfd, &ev);
                    }
                    else if (len == 0) {
                        close(clientfd);
                        ev.events = EPOLLIN | EPOLLET;
                        ev.data.fd = clientfd;
                        // 及时清除IO
                        epoll_ctl(epfd, EPOLL_CTL_DEL, clientfd, &ev);
                    }
                    else {
                        printf("Recv: %s, %d byte(s)\n", buffer, len);
                    }
                }
            }

        }
        
        return 0;
}

void NetWorkHelperService::do_run() {
    create_udp_broadcast(g_net_helper_udp_port);
}
