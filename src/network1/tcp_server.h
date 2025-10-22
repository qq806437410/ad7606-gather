
#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <thread>
#include <vector>
#include <functional>

class TCPServer 
{
public:
    TCPServer(int port);
    ~TCPServer();
    void start();
    void stop();

private:
    void handleClientRecv(int clientSocket);
    void handleClientSend(int clientSocket);
    void acceptConnections();

    int serverSocket;
    int port;
    bool running;
    std::vector<std::thread> clientThreads;
};
#endif
