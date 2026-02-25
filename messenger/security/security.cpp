#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <wincrypt.h> // Добавь это для HCRYPTPROV и CryptAcquireContext
#include <bcrypt.h>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>    // Решит ошибки std::ifstream in в этом файле
#include <cctype>

#pragma comment(lib, "advapi32.lib") 

static const std::string base64_chars =
"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64_encode(const unsigned char* buf, unsigned int bufLen) {
    std::string ret;
    int i = 0, j = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    while (bufLen--) {
        char_array_3[i++] = *(buf++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for (i = 0; i < 4; i++)
                ret += base64_chars[char_array_4[i]];
            i = 0;
        }
    }

    if (i) {
        for (j = i; j < 3; j++)
            char_array_3[j] = '\0';

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] = char_array_3[2] & 0x3f;

        for (j = 0; j < i + 1; j++)
            ret += base64_chars[char_array_4[j]];

        while (i++ < 3)
            ret += '=';
    }

    return ret;
}

int base64_decode(const std::string& encoded_string, unsigned char* decoded_bytes) {
    int in_len = encoded_string.size();
    int i = 0, j = 0, in_ = 0;
    unsigned char char_array_4[4], char_array_3[3];
    int decoded_len = 0;

    while (in_len-- && (encoded_string[in_] != '=') &&
        (isalnum(encoded_string[in_]) || encoded_string[in_] == '+' || encoded_string[in_] == '/')) {
        char_array_4[i++] = encoded_string[in_]; in_++;
        if (i == 4) {
            for (i = 0; i < 4; i++)
                char_array_4[i] = base64_chars.find(char_array_4[i]);

            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            for (i = 0; i < 3; i++)
                decoded_bytes[decoded_len++] = char_array_3[i];
            i = 0;
        }
    }

    if (i) {
        for (j = 0; j < i; j++)
            char_array_4[j] = base64_chars.find(char_array_4[j]);

        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);

        for (j = 0; j < i - 1; j++)
            decoded_bytes[decoded_len++] = char_array_3[j];
    }

    return decoded_len;
}

bool generateRandomBytes(unsigned char* buffer, size_t size) {
    HCRYPTPROV hProv = 0;
    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT))
        return false;
    bool success = CryptGenRandom(hProv, size, buffer);
    CryptReleaseContext(hProv, 0);
    return success;
}

std::string aes_encrypt(const std::string& plaintext, const unsigned char* key) {
    HCRYPTKEY hKey = 0;
    HCRYPTPROV hProv = 0;

    if (!CryptAcquireContext(&hProv, NULL, MS_ENHANCED_PROV, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return "";

    struct {
        BLOBHEADER hdr;
        DWORD keyLength;
        BYTE keyData[32];
    } keyBlob = { 0 };

    keyBlob.hdr.bType = PLAINTEXTKEYBLOB;
    keyBlob.hdr.bVersion = CUR_BLOB_VERSION;
    keyBlob.hdr.reserved = 0;
    keyBlob.hdr.aiKeyAlg = CALG_AES_256;
    keyBlob.keyLength = 32;
    memcpy(keyBlob.keyData, key, 32);

    if (!CryptImportKey(hProv, (BYTE*)&keyBlob, sizeof(keyBlob), 0, 0, &hKey)) {
        CryptReleaseContext(hProv, 0);
        return "";
    }

    DWORD mode = CRYPT_MODE_CBC;
    if (!CryptSetKeyParam(hKey, KP_MODE, (BYTE*)&mode, 0)) {
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    unsigned char iv[16];
    if (!generateRandomBytes(iv, sizeof(iv))) {
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    if (!CryptSetKeyParam(hKey, KP_IV, iv, 0)) {
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::vector<BYTE> outBuffer(plaintext.size() + 32);
    DWORD dataLen = plaintext.size();
    memcpy(outBuffer.data(), plaintext.data(), dataLen);

    if (!CryptEncrypt(hKey, 0, TRUE, 0, outBuffer.data(), &dataLen, outBuffer.size())) {
        DWORD err = GetLastError();
        std::cerr << "CryptEncrypt failed: " << err << std::endl;
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::string result;
    result.append((const char*)iv, sizeof(iv));
    result.append((const char*)outBuffer.data(), dataLen);

    CryptDestroyKey(hKey);
    CryptReleaseContext(hProv, 0);
    return result;
}

std::string aes_decrypt(const std::string& ciphertext, const unsigned char* key) {
    if (ciphertext.size() < 16) return "";

    HCRYPTKEY hKey = 0;
    HCRYPTPROV hProv = 0;

    if (!CryptAcquireContext(&hProv, NULL, MS_ENHANCED_PROV, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return "";

    struct {
        BLOBHEADER hdr;
        DWORD keyLength;
        BYTE keyData[32];
    } keyBlob = { 0 };

    keyBlob.hdr.bType = PLAINTEXTKEYBLOB;
    keyBlob.hdr.bVersion = CUR_BLOB_VERSION;
    keyBlob.hdr.reserved = 0;
    keyBlob.hdr.aiKeyAlg = CALG_AES_256;
    keyBlob.keyLength = 32;
    memcpy(keyBlob.keyData, key, 32);

    if (!CryptImportKey(hProv, (BYTE*)&keyBlob, sizeof(keyBlob), 0, 0, &hKey)) {
        CryptReleaseContext(hProv, 0);
        return "";
    }

    DWORD mode = CRYPT_MODE_CBC;
    if (!CryptSetKeyParam(hKey, KP_MODE, (BYTE*)&mode, 0)) {
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    unsigned char iv[16];
    memcpy(iv, ciphertext.data(), 16);
    if (!CryptSetKeyParam(hKey, KP_IV, iv, 0)) {
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::vector<BYTE> plainBuffer(ciphertext.size() - 16 + 32);
    DWORD dataLen = ciphertext.size() - 16;
    memcpy(plainBuffer.data(), ciphertext.data() + 16, dataLen);

    if (!CryptDecrypt(hKey, 0, TRUE, 0, plainBuffer.data(), &dataLen)) {
        DWORD err = GetLastError();
        std::cerr << "CryptDecrypt failed: " << err << std::endl;
        CryptDestroyKey(hKey);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    std::string result((char*)plainBuffer.data(), dataLen);

    CryptDestroyKey(hKey);
    CryptReleaseContext(hProv, 0);
    return result;
}

bool deriveKeyFromPassword(const std::string& password, unsigned char* derivedKey, size_t keySize) {
    if (keySize != 32) return false;

    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    bool ok = false;

    if (CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        if (CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
            if (CryptHashData(hHash, (BYTE*)password.data(), (DWORD)password.size(), 0)) {
                DWORD len = 32;
                if (CryptGetHashParam(hHash, HP_HASHVAL, derivedKey, &len, 0)) {
                    ok = true;
                }
            }
        }
        if (hHash) CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
    }
    return ok;
}

bool checkPasswordHash(const std::string& password, const std::string& storedHashFile) {
    unsigned char hash[32];
    if (!deriveKeyFromPassword(password, hash, 32)) return false;

    std::string computedHash(reinterpret_cast<char*>(hash), 32);

    std::ifstream in(storedHashFile, std::ios::binary);
    if (!in) return false;

    std::string stored((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    return computedHash == stored;
}

void savePasswordHash(const std::string& password, const std::string& storedHashFile) {
    unsigned char hash[32];
    if (!deriveKeyFromPassword(password, hash, 32)) {
        std::cout << "Ошибка вычисления хэша пароля\n";
        return;
    }

    std::ofstream out(storedHashFile, std::ios::binary);
    if (out) {
        out.write(reinterpret_cast<const char*>(hash), 32);
    }
}