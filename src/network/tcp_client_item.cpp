#include "tcp_client_item.h"
#include <iostream>
#include <unistd.h>
#include <cstring>

TCPClientItem::TCPClientItem(const std::string& serverIP, int serverPort) 
    : serverIP(serverIP), serverPort(serverPort), clientSocket(-1) {}

TCPClientItem::~TCPClientItem() {
    if (clientSocket > 0) close(clientSocket);
}

bool TCPClientItem::connectToServer() 
{
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket < 0) {
        perror("socket");
        return false;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(serverPort);
    inet_pton(AF_INET, serverIP.c_str(), &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("connect");
        close(clientSocket);
        return false;
    }

    return true;
}

void TCPClientItem::sendMessage(const std::string& message) 
{
    send(clientSocket, message.c_str(), message.length(), 0);
}

std::string TCPClientItem::receiveMessage() 
{
    char buffer[1024];
    int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (bytesRead <= 0) return "";
    buffer[bytesRead] = '\0';
    return std::string(buffer);
}