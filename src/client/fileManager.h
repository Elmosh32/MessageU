#pragma once
#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "protocol.h"

constexpr const char *SERVER_INFO_FILE_NAME = "server.info";
constexpr const char *USER_DATA_FILE_NAME = "my.info";

struct SavedClientInfo
{
    std::string username;
    std::array<uint8_t, ID_SIZE> clientId{};
    std::string privateKeyRaw;
    bool loaded = false;
};

class FileManager
{
public:
    static std::pair<std::string, std::string> getServerInfo(const std::string &filename = SERVER_INFO_FILE_NAME);
    static bool isRegistered(const std::string &filename = USER_DATA_FILE_NAME);
    static void saveClientData(const std::string &username,
                               const std::array<uint8_t, ID_SIZE> &clientId,
                               const std::string &privateKeyRaw,
                               const std::string &filename = USER_DATA_FILE_NAME);
    static SavedClientInfo loadClientData(const std::string &filename = USER_DATA_FILE_NAME);

    static std::string bytesToHex(const uint8_t *data, size_t len);
    static std::string bytesToHex(const std::array<uint8_t, ID_SIZE> &id);
    static std::array<uint8_t, ID_SIZE> hexToId16(const std::string &hexStr);
    static std::string stripNewlines(const std::string &str);

    static bool isPureAscii(const std::string &str);
    static bool readBinaryFile(const std::string &path, std::string &outData);
    static std::string writeTempFile(const std::string &data);
};

#endif // FILEMANAGER_H
