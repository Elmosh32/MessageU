#pragma once
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

constexpr size_t MAX_USERNAME_SIZE = 255;
constexpr size_t ID_SIZE = 16;
constexpr size_t PUBLIC_KEY_SIZE = 160;
constexpr size_t REQUEST_HEADER_SIZE = ID_SIZE + 1 + 2 + 4; // 23 bytes
constexpr size_t RESPONSE_HEADER_SIZE = 1 + 2 + 4;          // 7 bytes

enum class RequestCode : uint16_t
{
    Register = 600,
    UsersList = 601,
    GetUserPublicKey = 602,
    SendMsg = 603,
    SendMessageW = 603,
    GetPendingMessages = 604
};

enum class MessageType : uint8_t
{
    SymmetricKeyRequest = 1,
    SymmetricKeySend = 2,
    TextMessage = 3,
    FileMessage = 4
};

enum class ResponseCode : uint16_t
{
    RegistrationSuccess = 2100,
    UsersList = 2101,
    PublicKey = 2102,
    MessageSent = 2103,
    PendingMessages = 2104,
    GeneralError = 9000
};

struct ClientEntry
{
    std::array<uint8_t, ID_SIZE> id{};
    std::string name;
};

struct IncomingMessage
{
    std::array<uint8_t, ID_SIZE> fromClientId{};
    uint32_t messageId = 0;
    uint8_t messageType = 0;
    std::string content;
};

class Request
{
public:
    Request(RequestCode code,
            const std::array<uint8_t, ID_SIZE> &clientId,
            const std::string &payload,
            uint8_t version = 1);

    std::string pack() const;

    static std::string buildRegisterPayload(const std::string &name, const std::string &publicKey160);
    static std::string buildClientIdPayload(const std::array<uint8_t, ID_SIZE> &targetClientId);
    static std::string buildSendMessagePayload(const std::array<uint8_t, ID_SIZE> &targetClientId,
                                               MessageType msgType,
                                               const std::string &content);

private:
    std::array<uint8_t, ID_SIZE> m_clientId{};
    uint8_t m_version = 1;
    uint16_t m_code = 0;
    std::string m_payload;
};

class Response
{
public:
    Response() = default;
    Response(uint8_t version, uint16_t code, uint32_t payloadSize, const std::string &payload);

    static Response unpackHeaderAndPayload(const std::string &header7, const std::string &payload);
    void unpackFullBuffer(const std::string &buffer);

    bool responseIsValid() const;
    uint8_t getVersion() const;
    uint16_t getResponseCode() const;
    uint32_t getPayloadSize() const;
    const std::string &getPayload() const;

    std::vector<ClientEntry> parseUsersList() const;
    std::pair<std::array<uint8_t, ID_SIZE>, std::string> parsePublicKey() const;
    std::pair<std::array<uint8_t, ID_SIZE>, uint32_t> parseMessageSent() const;
    std::vector<IncomingMessage> parsePendingMessages() const;

private:
    uint8_t m_version = 0;
    uint16_t m_code = 0;
    uint32_t m_payloadSize = 0;
    std::string m_payload;
};

#endif // PROTOCOL_H
