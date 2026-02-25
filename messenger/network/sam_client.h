#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <iostream>
#pragma once
#include <string>

std::string aes_encrypt(const std::string& plaintext, const unsigned char* key);
std::string aes_decrypt(const std::string& ciphertext, const unsigned char* key);

class SAMClient {
public:
    SAMClient();
    ~SAMClient();

    SOCKET getControlSocket() const { return controlSock; }
    SOCKET getStreamSocket() const { return streamSock; }
    void resetStreamSocket() { streamSock = INVALID_SOCKET; }

    static bool isSAMRunning();

    bool connectControlSocket();
    bool hello();
    bool createSession(const std::string& id);
    bool acceptStream(const std::string& id);
    bool connectStream(const std::string& id, const std::string& destination);
    bool createSessionWithKey(const std::string& id, const std::string& privateKey);

    std::string getDestination() const;

private:
    SOCKET controlSock;
    SOCKET streamSock;
    std::string myDestination;

    static std::string receiveLine(SOCKET s);
};