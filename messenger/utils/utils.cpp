#include <winsock2.h>
#include <windows.h>
#include "utils.h"
#include "security/app_security.h" 
#include <iostream>
#include <conio.h>
#include <random>
#include <fstream>
#include <filesystem>
#include <thread>
#include <vector>

int getLimitedChoice(const std::string& validChars) {
    while (true) {
        char ch = _getch();

        if (validChars.find(ch) != std::string::npos) {
            std::cout << ch << std::endl;
            return ch - '0';
        }
    }
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

bool isSAMPortOpenAndResponding() {
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(7656);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        closesocket(s);
        return false;
    }

    std::string hello = "HELLO VERSION MIN=3.0 MAX=3.2\n";
    send(s, hello.c_str(), hello.size(), 0);

    char buf[256] = {};
    int len = recv(s, buf, sizeof(buf) - 1, 0);
    closesocket(s);

    if (len <= 0) return false;

    std::string response(buf, len);
    return response.find("RESULT=OK") != std::string::npos;
}

std::string generateRandomID() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 35);
    std::string id(10, ' ');
    for (char& c : id) {
        int r = dis(gen);
        c = (r < 10) ? ('0' + r) : ('a' + (r - 10));
    }
    return "session_" + id;
}

void loadHistory(const std::string& sessionID, bool ru, const unsigned char* aesKey, const unsigned char* fileEncKey) {
    const std::string historyFile = "data/" + sessionID + "_chat.enc";
    if (!std::filesystem::exists(historyFile)) {
        std::cout << (ru ? "Истории чата нет.\n" : "No chat history.\n");
        return;
    }

    std::ifstream inFile(historyFile, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) {
        std::cout << (ru ? "Не удалось открыть файл истории.\n" : "Cannot open history file.\n");
        return;
    }

    std::streamsize size = inFile.tellg();
    inFile.seekg(0, std::ios::beg);
    std::vector<char> buffer(size);
    if (!inFile.read(buffer.data(), size)) {
        std::cout << (ru ? "Ошибка чтения файла истории.\n" : "Error reading history file.\n");
        return;
    }

    std::string encryptedData(buffer.begin(), buffer.end());
    std::string data = aes_decrypt(encryptedData, fileEncKey);
    if (data.empty()) {
        std::cout << (ru ? "Ошибка расшифровки файла истории.\n" : "Error decrypting history file.\n");
        return;
    }

    std::cout << (ru ? "\nЗагруженная история чата:\n" : "\nLoaded chat history:\n");
    size_t pos = 0;
    while (pos < data.size()) {
        if (pos + 4 > data.size()) break;
        uint32_t msgLen = *reinterpret_cast<uint32_t*>(const_cast<char*>(data.data() + pos));
        pos += 4;
        if (pos + msgLen > data.size()) break;

        std::string encrypted = data.substr(pos, msgLen);
        std::string msg = aes_decrypt(encrypted, aesKey);
        if (!msg.empty()) {
            std::cout << msg << std::endl;
        }
        pos += msgLen;
    }
}

void chat(SAMClient& sam, const std::string& sessionID, bool saveHistory, bool ru, const unsigned char* aesKey, const unsigned char* fileEncKey) {
    SOCKET streamSock = sam.getStreamSocket();
    if (streamSock == INVALID_SOCKET) return;

    std::ofstream chatFile;
    if (saveHistory) {
        std::filesystem::create_directory("data");
        chatFile.open("data/" + sessionID + "_chat.enc", std::ios::binary | std::ios::app);
        if (!chatFile.is_open()) {
            std::cout << (ru ? "Не удалось открыть файл истории\n" : "Cannot open history file\n");
            return;
        }
    }

    std::thread recvThread([&]() {
        char buf[4096];
        while (true) {
            int len = recv(streamSock, buf, sizeof(buf), 0);
            if (len <= 0) break;
            std::string encrypted(buf, len);
            std::string msg = aes_decrypt(encrypted, aesKey);
            if (msg.empty()) {
                std::cout << (ru ? "Ошибка расшифровки\n" : "Decryption error\n");
                continue;
            }
            std::cout << (ru ? "Получено: " : "Received: ") << msg << std::endl;
            if (saveHistory) {
                std::string encryptedMsg = aes_encrypt("Them: " + msg + "\n", aesKey);
                uint32_t len = encryptedMsg.size();
                std::string toWrite(reinterpret_cast<const char*>(&len), 4);
                toWrite += encryptedMsg;
                std::string encryptedToWrite = aes_encrypt(toWrite, fileEncKey);
                chatFile.write(encryptedToWrite.data(), encryptedToWrite.size());
            }
        }
        });

    std::string input;
    while (true) {
        std::getline(std::cin, input);
        if (input == "/exit") break;
        std::string encrypted = aes_encrypt(input, aesKey);
        if (encrypted.empty()) {
            std::cout << (ru ? "Ошибка шифрования\n" : "Encryption error\n");
            continue;
        }
        send(streamSock, encrypted.c_str(), encrypted.size(), 0);
        std::cout << (ru ? "Отправлено: " : "Sent: ") << input << std::endl;
        if (saveHistory) {
            std::string encryptedMsg = aes_encrypt("Me: " + input + "\n", aesKey);
            uint32_t len = encryptedMsg.size();
            std::string toWrite(reinterpret_cast<const char*>(&len), 4);
            toWrite += encryptedMsg;
            std::string encryptedToWrite = aes_encrypt(toWrite, fileEncKey);
            chatFile.write(encryptedToWrite.data(), encryptedToWrite.size());
        }
    }

    recvThread.join();
    shutdown(streamSock, SD_BOTH);
    closesocket(streamSock);
    sam.resetStreamSocket();
    if (saveHistory) chatFile.close();
}