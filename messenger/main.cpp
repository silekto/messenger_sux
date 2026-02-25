#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

#include "security/app_security.h"
#include "utils/utils.h"
#include "network/sam_client.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "bcrypt.lib") 

using namespace std;
namespace fs = std::filesystem;

// Функция для Ctrl+C
BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    switch (fdwCtrlType) {
    case CTRL_C_EVENT:
        return TRUE; 
    default:
        return FALSE;
    }
}

int main() {
    SetConsoleCtrlHandler(CtrlHandler, TRUE);

    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cout << "WSAStartup failed\n";
        return 1;
    }

    std::filesystem::create_directory("data");
   
    bool running = true;
    bool ru = true;
    unsigned char fileEncKey[32] = { 0 };

    while (running) {
        clearScreen();
        std::cout << "1 = Русский\n2 = English\n0 = Выход\nВыбор: ";
        int lang = getLimitedChoice("012");

        if (lang == 0) { WSACleanup(); return 0; }
        ru = (lang == 1);

        clearScreen();
        std::cout << (ru ? "Скачать I2P для Windows? ...\n1 = Да\n2 = Нет\nВыбор: "
            : "Download I2P for Windows? ...\n1 = Yes\n2 = No\nChoise: ");
        
        if (getLimitedChoice("12") == 1) {
            const char* installerName = "i2pinstall_2.11.0_windows.exe";
            const std::string downloadUrl = "https://files.i2p.net/2.11.0/i2pinstall_2.11.0_windows.exe";

            const char* javaInstallerName = "jdk-17.0.12_windows-x64_bin.exe";
            const std::string javaDownloadUrl = "https://download.oracle.com/java/17/archive/jdk-17.0.12_windows-x64_bin.exe";

            std::string hideProgress = "$ProgressPreference = 'SilentlyContinue'; ";

            // 1. Скачивание I2P
            if (!std::filesystem::exists(installerName)) {
                std::cout << (ru ? "Скачивание I2P... Это может занять время.\n" : "Downloading I2P... This may take some time.\n");

                std::string powershellCmd = "powershell -Command \"" + hideProgress +
                    "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; " +
                    "Invoke-WebRequest -Uri '" + downloadUrl + "' -OutFile '" + installerName + "'\"";

                system(powershellCmd.c_str());
            }

            // 2. Скачивание Java
            if (!std::filesystem::exists(javaInstallerName)) {
                std::cout << (ru ? "Скачивание Java 17... Необходимо для работы I2P.\n" : "Downloading Java 17... Required for I2P to run.\n");

                std::string javaCmd = "powershell -Command \"" + hideProgress +
                    "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; " +
                    "Invoke-WebRequest -Uri '" + javaDownloadUrl + "' -OutFile '" + javaInstallerName + "'\"";

                system(javaCmd.c_str());
            }

            // 3. Запуск установщика Java с ожиданием после
            if (std::filesystem::exists(javaInstallerName)) {
                std::cout << (ru ? "Запуск установки Java 17. Дождитесь закрытия установщика...\n" : "Launching Java 17 installer. Wait for it to close...\n");

                std::string installWaitCmd = "powershell -Command \"$p = Start-Process '" + std::string(javaInstallerName) + "' -PassThru; Wait-Process -InputObject $p\"";
                system(installWaitCmd.c_str());

                clearScreen();
                std::cout << (ru ? "Java установлена. Ожидание инициализации системы...\n" : "Java installed. Waiting for system initialization...\n");
                Sleep(5000); 
            }

            // 4. Запуск установщика I2P
            if (std::filesystem::exists(installerName)) {
                std::cout << (ru ? "Запуск установки I2P... Установите программу и закройте окно установщика.\n"
                    : "Launching I2P installer... Please complete the installation and close the window.\n");

                std::string installI2PWaitCmd = "powershell -Command \"$p = Start-Process '" + std::string(installerName) + "' -PassThru; Wait-Process -InputObject $p\"";

                system(installI2PWaitCmd.c_str());

                std::cout << (ru ? "Установка I2P завершена.\n" : "I2P installation finished.\n");
                Sleep(2000);
            }
        }

        clearScreen();
        while (running) {
            bool firstRun = !std::filesystem::exists("data/nickname.txt");
            int authAction = 1;

            if (!firstRun) {
                clearScreen();
                std::cout << (ru ? "1 = Войти\n2 = Сбросить данные и историю\n0 = Выход\nВыбор: "
                    : "1 = Login\n2 = Reset data and history\n0 = Exit\nChoice: ");
                authAction = getLimitedChoice("012");
            }

            if (authAction == 0) return 0; 

            if (authAction == 2) {
                std::cout << (ru ? "\nВы уверены?\n1 = Да\n2 = Нет\nВыбор: " : "\nAre you sure?\n1 = Yes\n2 = No\nChoise: ");
                if (getLimitedChoice("12") == 1) {
                    std::filesystem::remove_all("data");
                    std::filesystem::create_directory("data");
                    std::cout << (ru ? "Данные удалены.\n" : "Data deleted.\n");
                    Sleep(1000);
                    continue;
                }
                continue;
            }
        

            // Проверка и установка никнейма
            const std::string nicknameFile = "data/nickname.txt";
            std::string nickname;
            if (!std::filesystem::exists(nicknameFile)) {
                clearScreen();
                std::cout << (ru ? "Введите ваш никнейм: " : "Enter your nickname: ");
                std::getline(std::cin, nickname);
                std::ofstream nickOut(nicknameFile);
                if (nickOut.is_open()) {
                    nickOut << nickname;
                }
                else {
                    std::cout << (ru ? "Ошибка сохранения никнейма.\n" : "Failed to save nickname.\n");
                }
            }
            else {
                std::ifstream nickIn(nicknameFile);
                if (nickIn.is_open()) {
                    std::getline(nickIn, nickname);
                }
            }

            // Проверка/установка пароля
            const std::string passwordHashFile = "data/password_hash.bin";
            const std::string encKeyFile = "data/file_enc_key.enc";
            std::string password;

            bool passwordSet = std::filesystem::exists(passwordHashFile) && std::filesystem::exists(encKeyFile);

            if (!passwordSet) {
                std::cout << (ru ? "Установите пароль для защиты файлов: "
                    : "Set a password to protect files: ");
                std::getline(std::cin, password);

                if (password.empty()) {
                    std::cout << (ru ? "Пароль не может быть пустым.\n" : "Password cannot be empty.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }

                savePasswordHash(password, passwordHashFile);

                if (!generateRandomBytes(fileEncKey, 32)) {
                    std::cout << (ru ? "Ошибка генерации ключа шифрования.\n" : "Failed to generate encryption key.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }

                unsigned char xorKey[32];
                if (!deriveKeyFromPassword(password, xorKey, 32)) {
                    std::cout << (ru ? "Ошибка вычисления ключа XOR.\n" : "Failed to derive XOR key.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }

                std::string encKey(32, 0);
                for (int i = 0; i < 32; ++i) {
                    encKey[i] = fileEncKey[i] ^ xorKey[i];
                }

                std::ofstream keyOut(encKeyFile, std::ios::binary);
                if (!keyOut) {
                    std::cout << (ru ? "Не удалось сохранить ключ.\n" : "Failed to save key.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }
                keyOut.write(encKey.data(), 32);

                std::cout << (ru ? "Пароль установлен, ключ защищён.\n"
                    : "Password set, key protected.\n");
            }
            else {
                std::cout << (ru ? "Введите пароль для доступа: " : "Enter password: ");
                std::getline(std::cin, password);

                if (!checkPasswordHash(password, passwordHashFile)) {
                    std::cout << (ru ? "Неверный пароль.\n" : "Incorrect password.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }

                std::ifstream keyIn(encKeyFile, std::ios::binary | std::ios::ate);
                if (!keyIn) {
                    std::cout << (ru ? "Не удалось открыть файл ключа.\n" : "Cannot open key file.\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }

                std::streamsize sz = keyIn.tellg();
                if (sz != 32) {
                    std::cout << (ru ? "Файл ключа повреждён (неверный размер).\n" : "Key file corrupted (wrong size).\n");
                    std::cout << "\nНажмите Enter для выхода...\n";
                    std::cin.get();
                    WSACleanup();
                    return 1;
                }
                keyIn.seekg(0, std::ios::beg);
                std::string encData(sz, 0);
                keyIn.read(&encData[0], sz);

                unsigned char xorKey[32];
                deriveKeyFromPassword(password, xorKey, 32);

                for (int i = 0; i < 32; ++i) {
                    fileEncKey[i] = static_cast<unsigned char>(encData[i]) ^ xorKey[i];
                }
            }
            std::cout << (ru ? "Доступ разрешён.\n" : "Access granted.\n");
            break;
        }

        // Проверка SAM 
        std::cout << (ru ? "Проверка I2P/SAM... " : "Checking I2P/SAM... ");

        if (!isSAMPortOpenAndResponding()) {
            std::cout << (ru ? "не удалось подключиться.\n\n"
                "Возможные причины:\n"
                "• I2P не запущен\n"
                "• SAM Bridge выключен в настройках I2P\n"
                "• другой процесс занял порт 7656\n\n"
                "Запустите I2P → включите SAM в настройках → перезапустите программу.\n"
                : "connection failed.\n\n"
                "Possible reasons:\n"
                "• I2P is not running\n"
                "• SAM Bridge is disabled in I2P settings\n"
                "• another process is using port 7656\n\n"
                "Start I2P → enable SAM bridge → restart the program.\n");
            std::cout << "\nPress Enter to exit...\n";
            std::cin.get();
            WSACleanup();
            return 1;
        }

        std::cout << (ru ? "успешно.\n\n" : "success.\n\n");

        bool sessionMenu = true;
        while (sessionMenu) {
            clearScreen();
            std::cout << (ru ? "\n1 = Войти в сессию\n2 = Создать новую сессию\n0 = Назад\nВыбор: "
                : "\n1 = Login to session\n2 = Create new session\n0 = Back\nChoice: ");
            int mode = getLimitedChoice("012");
            if (mode == 0) { sessionMenu = false; break; }

            SAMClient sam;
            if (!sam.connectControlSocket() || !sam.hello()) {
                std::cout << (ru ? "Ошибка: I2P/SAM недоступен.\n" : "Error: I2P/SAM unavailable.\n");
                std::cout << (ru ? "Нажмите Enter..." : "Press Enter...");
                std::cin.get();
                continue;
            }

            std::string sessionID;
            std::string sessionKey;
            unsigned char aesKey[32] = { 0 };
            bool saveHistory = false;

            // Вход в сессию
            if (mode == 1) {
                clearScreen();
                std::cout << (ru ? "ID сессии: " : "Session ID: ");
                std::cin >> sessionID;
                std::cout << (ru ? "I2P Destination: " : "I2P Destination: ");
                std::cin >> sessionKey;

                std::string aesBase64;
                std::cout << (ru ? "AES-256 ключ (Base64): " : "AES-256 key (Base64): ");
                std::cin >> aesBase64;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                if (base64_decode(aesBase64, aesKey) != 32) {
                    std::cout << (ru ? "Ошибка: Неверный ключ!\n" : "Error: Invalid key!\n");
                    std::cin.get();
                    continue;
                }

                if (!sam.createSessionWithKey(sessionID, sessionKey)) {
                    std::cout << (ru ? "Ошибка создания сессии.\n" : "Session creation failed.\n");
                    std::cin.get();
                    continue;
                }
            }

            // Создание сессии 
            else if (mode == 2) {
                clearScreen();
                std::cout << (ru ? "Создание сессии... Ждите.\n" : "Creating session... Wait.\n");

                sessionID = generateRandomID();

                if (!sam.createSession(sessionID)) {
                    std::cout << (ru ? "Ошибка при создании сессии в SAM.\n" : "Error creating session in SAM.\n");
                    std::cin.get();
                    continue;
                }

                sessionKey = sam.getDestination();
                generateRandomBytes(aesKey, 32);

                std::ofstream keyFile("chat.key");
                if (keyFile.is_open()) {
                    keyFile << sessionKey;
                    keyFile.close();
                }

                std::ofstream aesFile("encryption.key");
                if (aesFile.is_open()) {
                    aesFile << base64_encode(aesKey, 32);
                    aesFile.close();
                }

                clearScreen();
                if (ru) {
                    std::cout << "=== СЕССИЯ СОЗДАНА ===\n";
                    std::cout << "ID сессии: " << sessionID << "\n\n";
                    std::cout << "Ключи сохранены в файлы в папке программы:\n";
                    std::cout << "1. chat.key (Ваш I2P Destination)\n";
                    std::cout << "2. encryption.key (Ваш AES ключ)\n\n";
                    std::cout << "Передайте собеседнику ID и содержимое этих файлов.\n";
                    std::cout << "======================\n";
                }
                else {
                    std::cout << "=== SESSION CREATED ===\n";
                    std::cout << "Session ID: " << sessionID << "\n\n";
                    std::cout << "Keys have been saved to files in the program folder:\n";
                    std::cout << "1. chat.key (Your I2P Destination)\n";
                    std::cout << "2. encryption.key (Your AES key)\n\n";
                    std::cout << "Give the ID and the content of these files to your partner.\n";
                    std::cout << "======================\n";
                }
            }

            // Общая логика чата
            std::cout << (ru ? "\nСохранять историю?\n1 = Да\n0 = Нет\nВыбор: " : "\nSave history?\n1 = Yes\n0 = No\nChoise: ");
            saveHistory = (getLimitedChoice("01") == 1);

            if (saveHistory) {
                loadHistory(sessionID, ru, aesKey, fileEncKey);
            }

            bool inSession = true;
            while (inSession) {
                clearScreen();
                std::cout << (ru ? "\n1 = Ждать входящее соединение\n2 = Подключиться к другому\n0 = Назад\nВыбор: "
                    : "\nClick 1 to wait for connection\n2 = Connect to other\n0 = Back\nChoice: ");
                int choice = getLimitedChoice("012");

                if (choice == 0) {
                    inSession = false;
                    break;
                }

                if (choice == 1) {
                    std::cout << (ru ? "Ожидание... (собеседник должен подключиться)\n" : "Waiting... (partner must connect)\n");
                    if (sam.acceptStream(sessionID)) {
                        chat(sam, sessionID, saveHistory, ru, aesKey, fileEncKey);
                    }
                }
                else if (choice == 2) {
                    std::string target;
                    std::cout << (ru ? "Введите Destination собеседника: " : "Enter partner Destination: ");
                    std::cin >> target;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (sam.connectStream(sessionID, target)) {
                        chat(sam, sessionID, saveHistory, ru, aesKey, fileEncKey);
                    }
                }
            }
        }

        std::cout << (ru ? "\nПрограмма завершена.\n" : "\nProgram finished.\n");
        std::cin.get();

        WSACleanup();
        return 0;
    }
}