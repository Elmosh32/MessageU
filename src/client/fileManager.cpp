#include "fileManager.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "security/Base64Wrapper.h"

std::pair<std::string, std::string> FileManager::getServerInfo(const std::string &filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        throw std::runtime_error("Could not open " + filename);
    }
    std::string line;
    if (!std::getline(file, line))
    {
        throw std::runtime_error("Empty " + filename);
    }
    line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
    line.erase(std::remove(line.begin(), line.end(), '\n'), line.end());

    auto colonPos = line.find(':');
    if (colonPos == std::string::npos)
    {
        throw std::runtime_error("Invalid format in " + filename);
    }
    std::string ip = line.substr(0, colonPos);
    std::string port = line.substr(colonPos + 1);
    if (ip.empty() || port.empty())
    {
        throw std::runtime_error("Invalid IP or port in " + filename);
    }
    return {ip, port};
}

bool FileManager::isRegistered(const std::string &filename)
{
    return std::filesystem::exists(filename);
}

std::string FileManager::stripNewlines(const std::string &str)
{
    std::string out;
    out.reserve(str.size());
    for (char c : str)
    {
        if (c != '\r' && c != '\n')
        {
            out.push_back(c);
        }
    }
    return out;
}

void FileManager::saveClientData(const std::string &username,
                                 const std::array<uint8_t, ID_SIZE> &clientId,
                                 const std::string &privateKeyRaw,
                                 const std::string &filename)
{
    std::ofstream out(filename, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        throw std::runtime_error("Failed to open " + filename + " for writing");
    }
    std::string b64Priv = stripNewlines(Base64Wrapper::encode(privateKeyRaw));
    out << username << "\n";
    out << bytesToHex(clientId) << "\n";
    out << b64Priv << "\n";
}

SavedClientInfo FileManager::loadClientData(const std::string &filename)
{
    std::ifstream in(filename);
    if (!in.is_open())
    {
        throw std::runtime_error("Failed to open " + filename);
    }

    SavedClientInfo info;
    std::string hexId;
    std::string b64Priv;
    std::string line;

    if (!std::getline(in, info.username) || !std::getline(in, hexId))
    {
        throw std::runtime_error("Corrupted " + filename);
    }
    info.username = stripNewlines(info.username);
    hexId = stripNewlines(hexId);

    while (std::getline(in, line))
    {
        b64Priv += stripNewlines(line);
    }

    if (info.username.empty() || info.username.size() >= MAX_USERNAME_SIZE)
    {
        throw std::runtime_error("Invalid username in " + filename);
    }

    info.clientId = hexToId16(hexId);
    info.privateKeyRaw = Base64Wrapper::decode(b64Priv);
    if (info.privateKeyRaw.empty())
    {
        throw std::runtime_error("Invalid private key in " + filename);
    }
    info.loaded = true;
    return info;
}

std::string FileManager::bytesToHex(const uint8_t *data, size_t len)
{
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i)
    {
        oss << std::setw(2) << static_cast<unsigned int>(data[i]);
    }
    return oss.str();
}

std::string FileManager::bytesToHex(const std::array<uint8_t, ID_SIZE> &id)
{
    return bytesToHex(id.data(), id.size());
}

std::array<uint8_t, ID_SIZE> FileManager::hexToId16(const std::string &hexStr)
{
    if (hexStr.size() != ID_SIZE * 2)
    {
        throw std::invalid_argument("Invalid hex ID length");
    }
    std::array<uint8_t, ID_SIZE> out{};
    for (size_t i = 0; i < ID_SIZE; ++i)
    {
        std::string byteHex = hexStr.substr(i * 2, 2);
        char *endPtr = nullptr;
        unsigned long val = std::strtoul(byteHex.c_str(), &endPtr, 16);
        if (endPtr == byteHex.c_str() || *endPtr != '\0' || val > 0xFFUL)
        {
            throw std::invalid_argument("Invalid hex character in ID");
        }
        out[i] = static_cast<uint8_t>(val);
    }
    return out;
}

bool FileManager::isPureAscii(const std::string &str)
{
    for (unsigned char c : str)
    {
        if (c > 0x7F)
        {
            return false;
        }
    }
    return true;
}

bool FileManager::readBinaryFile(const std::string &path, std::string &outData)
{
    if (!isPureAscii(path))
    {
        return false;
    }
    std::error_code ec;
    if (!std::filesystem::exists(path, ec) || !std::filesystem::is_regular_file(path, ec))
    {
        return false;
    }
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
    {
        return false;
    }
    std::streamsize size = file.tellg();
    if (size < 0)
    {
        return false;
    }
    file.seekg(0, std::ios::beg);
    outData.resize(static_cast<size_t>(size));
    if (size > 0 && !file.read(outData.data(), size))
    {
        return false;
    }
    return true;
}

std::string FileManager::writeTempFile(const std::string &data)
{
    std::filesystem::path tmpDir;
    const char *tmpEnv = std::getenv("TMP");
    if (tmpEnv && *tmpEnv)
    {
        tmpDir = tmpEnv;
    }
    else
    {
        tmpDir = std::filesystem::temp_directory_path();
    }
    std::filesystem::create_directories(tmpDir);

    static uint64_t counter = 0;
    ++counter;
    std::filesystem::path outPath = tmpDir / ("messageu_recv_" + std::to_string(counter) + ".bin");
    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open())
    {
        throw std::runtime_error("Failed to create temp file in TMP");
    }
    if (!data.empty())
    {
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
    }
    out.close();
    return outPath.string();
}
