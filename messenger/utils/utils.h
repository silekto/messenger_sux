#ifndef UTILS_H
#define UTILS_H

#include <string>
#include "network/sam_client.h"

int getLimitedChoice(const std::string& validChars);
void clearScreen();
bool isSAMPortOpenAndResponding();
std::string generateRandomID();
void loadHistory(const std::string& sessionID, bool ru, const unsigned char* aesKey, const unsigned char* fileEncKey);
void chat(SAMClient& sam, const std::string& sessionID, bool saveHistory, bool ru, const unsigned char* aesKey, const unsigned char* fileEncKey);

#endif // UTILS_H