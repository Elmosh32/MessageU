#include "protocol.h"
#undef SendMessage
namespace
{

    void appendU16LE(std::string &dst, uint16_t val)
    {
        uint8_t b[2] = {
            static_cast<uint8_t>(val & 0xFFu),
            static_cast<uint8_t>((val >> 8) & 0xFFu)};
        dst.append(reinterpret_cast<const char *>(b), 2);
    }

    void appendU32LE(std::string &dst, uint32_t val)
    {
        uint8_t b[4] = {
            static_cast<uint8_t>(val & 0xFFu),
            static_cast<uint8_t>((val >> 8) & 0xFFu),
            static_cast<uint8_t>((val >> 16) & 0xFFu),
            static_cast<uint8_t>((val >> 24) & 0xFFu)};
        dst.append(reinterpret_cast<const char *>(b), 4);
    }

    uint16_t readU16LE(const char *src)
    {
        const auto *b = reinterpret_cast<const uint8_t *>(src);
        return static_cast<uint16_t>(b[0]) |
               (static_cast<uint16_t>(b[1]) << 8);
    }

    uint32_t readU32LE(const char *src)
    {
        const auto *b = reinterpret_cast<const uint8_t *>(src);
        return static_cast<uint32_t>(b[0]) |
               (static_cast<uint32_t>(b[1]) << 8) |
               (static_cast<uint32_t>(b[2]) << 16) |
               (static_cast<uint32_t>(b[3]) << 24);
    }

    std::array<uint8_t, ID_SIZE> readId16(const char *src)
    {
        std::array<uint8_t, ID_SIZE> id{};
        std::memcpy(id.data(), src, ID_SIZE);
        return id;
    }

} // namespace

Request::Request(RequestCode code,
                 const std::array<uint8_t, ID_SIZE> &clientId,
                 const std::string &payload,
                 uint8_t version)
    : m_clientId(clientId),
      m_version(version),
      m_code(static_cast<uint16_t>(code)),
      m_payload(payload) {}

std::string Request::pack() const
{
    std::string buffer;
    buffer.reserve(REQUEST_HEADER_SIZE + m_payload.size());
    buffer.append(reinterpret_cast<const char *>(m_clientId.data()), ID_SIZE);
    buffer.push_back(static_cast<char>(m_version));
    appendU16LE(buffer, m_code);
    appendU32LE(buffer, static_cast<uint32_t>(m_payload.size()));
    buffer.append(m_payload);
    return buffer;
}

std::string Request::buildRegisterPayload(const std::string &name, const std::string &publicKey160)
{
    if (name.empty() || name.size() >= MAX_USERNAME_SIZE)
    {
        throw std::invalid_argument("Invalid username length");
    }
    if (publicKey160.size() != PUBLIC_KEY_SIZE)
    {
        throw std::invalid_argument("Public key must be 160 bytes");
    }
    std::string payload(MAX_USERNAME_SIZE, '\0');
    std::memcpy(payload.data(), name.data(), name.size());
    payload.append(publicKey160);
    return payload;
}

std::string Request::buildClientIdPayload(const std::array<uint8_t, ID_SIZE> &targetClientId)
{
    return std::string(reinterpret_cast<const char *>(targetClientId.data()), ID_SIZE);
}

std::string Request::buildSendMessagePayload(const std::array<uint8_t, ID_SIZE> &targetClientId,
                                             MessageType msgType,
                                             const std::string &content)
{
    std::string payload;
    payload.reserve(ID_SIZE + 1 + 4 + content.size());
    payload.append(reinterpret_cast<const char *>(targetClientId.data()), ID_SIZE);
    payload.push_back(static_cast<char>(static_cast<uint8_t>(msgType)));
    appendU32LE(payload, static_cast<uint32_t>(content.size()));
    payload.append(content);
    return payload;
}

Response::Response(uint8_t version, uint16_t code, uint32_t payloadSize, const std::string &payload)
    : m_version(version), m_code(code), m_payloadSize(payloadSize), m_payload(payload) {}

Response Response::unpackHeaderAndPayload(const std::string &header7, const std::string &payload)
{
    if (header7.size() != RESPONSE_HEADER_SIZE)
    {
        throw std::invalid_argument("Invalid response header size");
    }
    uint8_t ver = static_cast<uint8_t>(header7[0]);
    uint16_t code = readU16LE(header7.data() + 1);
    uint32_t size = readU32LE(header7.data() + 3);
    if (payload.size() != size)
    {
        throw std::out_of_range("Payload size mismatch");
    }
    return Response(ver, code, size, payload);
}

void Response::unpackFullBuffer(const std::string &buffer)
{
    if (buffer.size() < RESPONSE_HEADER_SIZE)
    {
        throw std::out_of_range("Buffer too small for response header");
    }
    uint8_t ver = static_cast<uint8_t>(buffer[0]);
    uint16_t code = readU16LE(buffer.data() + 1);
    uint32_t size = readU32LE(buffer.data() + 3);
    if (buffer.size() < RESPONSE_HEADER_SIZE + static_cast<size_t>(size))
    {
        throw std::out_of_range("Buffer too small for response payload");
    }
    m_version = ver;
    m_code = code;
    m_payloadSize = size;
    m_payload = buffer.substr(RESPONSE_HEADER_SIZE, size);
}

bool Response::responseIsValid() const
{
    return m_code != static_cast<uint16_t>(ResponseCode::GeneralError) && m_code != 0;
}

uint8_t Response::getVersion() const { return m_version; }
uint16_t Response::getResponseCode() const { return m_code; }
uint32_t Response::getPayloadSize() const { return m_payloadSize; }
const std::string &Response::getPayload() const { return m_payload; }

std::vector<ClientEntry> Response::parseUsersList() const
{
    constexpr size_t entrySize = ID_SIZE + MAX_USERNAME_SIZE;
    if (m_payload.size() % entrySize != 0)
    {
        throw std::runtime_error("Invalid users list payload size");
    }
    size_t count = m_payload.size() / entrySize;
    std::vector<ClientEntry> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        const char *base = m_payload.data() + i * entrySize;
        ClientEntry entry;
        entry.id = readId16(base);
        const char *namePtr = base + ID_SIZE;
        size_t nameLen = strnlen(namePtr, MAX_USERNAME_SIZE);
        entry.name.assign(namePtr, nameLen);
        result.push_back(std::move(entry));
    }
    return result;
}

std::pair<std::array<uint8_t, ID_SIZE>, std::string> Response::parsePublicKey() const
{
    constexpr size_t expected = ID_SIZE + PUBLIC_KEY_SIZE;
    if (m_payload.size() != expected)
    {
        throw std::runtime_error("Invalid public key payload size");
    }
    auto id = readId16(m_payload.data());
    std::string key(m_payload.data() + ID_SIZE, PUBLIC_KEY_SIZE);
    return {id, std::move(key)};
}

std::pair<std::array<uint8_t, ID_SIZE>, uint32_t> Response::parseMessageSent() const
{
    constexpr size_t expected = ID_SIZE + 4;
    if (m_payload.size() != expected)
    {
        throw std::runtime_error("Invalid message-sent payload size");
    }
    auto id = readId16(m_payload.data());
    uint32_t msgId = readU32LE(m_payload.data() + ID_SIZE);
    return {id, msgId};
}

std::vector<IncomingMessage> Response::parsePendingMessages() const
{
    std::vector<IncomingMessage> messages;
    size_t offset = 0;
    while (offset < m_payload.size())
    {
        constexpr size_t minEntryHeader = ID_SIZE + 4 + 1 + 4; // 25 bytes
        if (m_payload.size() - offset < minEntryHeader)
        {
            throw std::runtime_error("Truncated pending message header");
        }
        IncomingMessage msg;
        msg.fromClientId = readId16(m_payload.data() + offset);
        msg.messageId = readU32LE(m_payload.data() + offset + ID_SIZE);
        msg.messageType = static_cast<uint8_t>(m_payload[offset + ID_SIZE + 4]);
        uint32_t contentSize = readU32LE(m_payload.data() + offset + ID_SIZE + 5);
        offset += minEntryHeader;

        if (m_payload.size() - offset < static_cast<size_t>(contentSize))
        {
            throw std::runtime_error("Truncated pending message content");
        }
        msg.content.assign(m_payload.data() + offset, contentSize);
        offset += contentSize;
        messages.push_back(std::move(msg));
    }
    return messages;
}
