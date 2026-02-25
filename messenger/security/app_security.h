#ifndef SECURITY_H
#define SECURITY_H

#include <string>
#include <vector>

// Функции Base64
std::string base64_encode(const unsigned char* buf, unsigned int bufLen);
int base64_decode(const std::string& encoded_string, unsigned char* decoded_bytes);

// Генерация случайных байт
bool generateRandomBytes(unsigned char* buffer, size_t size);

// AES-256-CBC шифрование и расшифровка
std::string aes_encrypt(const std::string& plaintext, const unsigned char* key);
std::string aes_decrypt(const std::string& ciphertext, const unsigned char* key);

// Работа с паролями
bool deriveKeyFromPassword(const std::string& password, unsigned char* derivedKey, size_t keySize);
bool checkPasswordHash(const std::string& password, const std::string& storedHashFile);
void savePasswordHash(const std::string& password, const std::string& storedHashFile);

#endif // SECURITY_H