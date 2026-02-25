#include "sam_client.h"
#include <iostream>

SAMClient::SAMClient() :
    controlSock(INVALID_SOCKET),
    streamSock(INVALID_SOCKET) {
}

SAMClient::~SAMClient() {
    if (controlSock != INVALID_SOCKET)
        closesocket(controlSock);

    if (streamSock != INVALID_SOCKET)
        closesocket(streamSock);
}

bool SAMClient::isSAMRunning() {
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET)
        return false;

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(7656);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        closesocket(s);
        return false;
    }

    std::string hello = "HELLO VERSION MIN=3.0 MAX=3.2\n";
    send(s, hello.c_str(), hello.size(), 0);

    std::string reply = receiveLine(s);

    closesocket(s);

    return reply.find("RESULT=OK") != std::string::npos;
}

bool SAMClient::connectControlSocket() {
    controlSock = socket(AF_INET, SOCK_STREAM, 0);
    if (controlSock == INVALID_SOCKET)
        return false;

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(7656);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    return connect(controlSock, (sockaddr*)&server, sizeof(server)) != SOCKET_ERROR;
}

bool SAMClient::hello() {
    std::string cmd = "HELLO VERSION MIN=3.0 MAX=3.2\n";
    send(controlSock, cmd.c_str(), cmd.size(), 0);

    std::string reply = receiveLine(controlSock);
    return reply.find("RESULT=OK") != std::string::npos;
}

bool SAMClient::createSession(const std::string& id) {
    std::string cmd = "SESSION CREATE STYLE=STREAM ID=" + id + " DESTINATION=TRANSIENT\n";

    send(controlSock, cmd.c_str(), cmd.size(), 0);

    std::string reply = receiveLine(controlSock);

    if (reply.find("RESULT=OK") == std::string::npos)
        return false;

    size_t pos = reply.find("DESTINATION=");
    if (pos != std::string::npos)
        myDestination = reply.substr(pos + 12);

    return true;
}

bool SAMClient::acceptStream(const std::string& id) {
    streamSock = socket(AF_INET, SOCK_STREAM, 0);
    if (streamSock == INVALID_SOCKET)
        return false;

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(7656);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(streamSock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR)
        return false;

    std::string helloCmd = "HELLO VERSION MIN=3.0 MAX=3.2\n";
    send(streamSock, helloCmd.c_str(), helloCmd.size(), 0);
    receiveLine(streamSock);  // Ответ на HELLO

    std::string cmd = "STREAM ACCEPT ID=" + id + "\n";
    send(streamSock, cmd.c_str(), cmd.size(), 0);

    std::string reply = receiveLine(streamSock);

    std::cout << "SAM reply: " << reply << std::endl;

    return reply.find("RESULT=OK") != std::string::npos;
}

bool SAMClient::connectStream(const std::string& id, const std::string& destination) {
    streamSock = socket(AF_INET, SOCK_STREAM, 0);
    if (streamSock == INVALID_SOCKET)
        return false;

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(7656);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(streamSock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR)
        return false;

    std::string helloCmd = "HELLO VERSION MIN=3.0 MAX=3.2\n";
    send(streamSock, helloCmd.c_str(), helloCmd.size(), 0);
    receiveLine(streamSock);  // Ответ на HELLO

    std::string cmd = "STREAM CONNECT ID=" + id + " DESTINATION=" + destination + "\n";
    send(streamSock, cmd.c_str(), cmd.size(), 0);

    std::string reply = receiveLine(streamSock);

    std::cout << "SAM reply: " << reply << std::endl;

    return reply.find("RESULT=OK") != std::string::npos;
}

bool SAMClient::createSessionWithKey(const std::string& id, const std::string& privateKey) {
    std::string cmd = "SESSION CREATE STYLE=STREAM ID=" + id + " DESTINATION=" + privateKey + "\n";

    send(controlSock, cmd.c_str(), cmd.size(), 0);

    std::string reply = receiveLine(controlSock);

    return reply.find("RESULT=OK") != std::string::npos;
}

std::string SAMClient::receiveLine(SOCKET s) {
    std::string result;
    char c;

    while (recv(s, &c, 1, 0) > 0) {
        if (c == '\n')
            break;
        result += c;
    }

    return result;
}

std::string SAMClient::getDestination() const {
    return myDestination;
}