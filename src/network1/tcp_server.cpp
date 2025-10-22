#include "tcp_server.h"
#include <iostream>
#include <unistd.h>
#include <cstring>

TCPServer::TCPServer(int port) : port(port), running(false) {}

TCPServer::~TCPServer() {
    stop();
}

void TCPServer::start() 
{
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    if (listen(serverSocket, 5) < 0) {
        perror("listen");
        close(serverSocket);
        exit(EXIT_FAILURE);
    }

    running = true;
    std::thread acceptor(&TCPServer::acceptConnections, this);
    acceptor.detach();
}

void TCPServer::stop() 
{
    running = false;
    close(serverSocket);
    for (auto& thread : clientThreads) {
        if (thread.joinable()) thread.join();
    }
}

void TCPServer::acceptConnections() 
{
    while (running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
        
        if (clientSocket < 0) {
            if (running) perror("accept");
            continue;
        }

        clientThreads.emplace_back(&TCPServer::handleClientRecv, this, clientSocket);
        clientThreads.emplace_back(&TCPServer::handleClientSend, this, clientSocket);
    }
}

void TCPServer::handleClientSend(int clientSocket) 
{
    char buffer[1024];
    while (true) {
        
        send(clientSocket, buffer, 1024, 0);
    }

    close(clientSocket);
}

void TCPServer::handleClientRecv(int clientSocket) 
{
    char buffer[1024];
    while (true) {
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesRead <= 0) break;
        
        buffer[bytesRead] = '\0';
        std::cout << "Received: " << buffer << std::endl;
    }

    close(clientSocket);
}
