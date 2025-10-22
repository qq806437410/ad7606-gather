#ifndef TCP_CLIENT_ITEM_H
#define TCP_CLIENT_ITEM_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <string>
#include <arpa/inet.h>

class TCPClientItem 
{
public:
    TCPClientItem(const std::string& serverIP, int serverPort);
    ~TCPClientItem();
    bool connectToServer();
    void sendMessage(const std::string& message);
    std::string receiveMessage();

private:
    int clientSocket;
    std::string serverIP;
    int serverPort;
};

#endif