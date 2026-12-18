#include "client.h"

#include <cstring>
#include <stdexcept>

Client::Client()
{
    ensureLoadedFromDisk();
}

bool Client::isRegistered() const
{
    return FileManager::isRegistered();
}

void Client::ensureLoadedFromDisk()
{
    if (!FileManager::isRegistered())
    {
        return;
    }
    if (m_rsaPriv != nullptr && !m_username.empty())
    {
        return;
    }
    SavedClientInfo info = FileManager::loadClientData();
    m_username = info.username;
    m_clientId = info.clientId;
    m_privateKeyRaw = info.privateKeyRaw;
    m_rsaPriv = std::make_unique<RSAPrivateWrapper>(m_privateKeyRaw);
}

void Client::prepareNewRegistration(const std::string &username)
{
    m_username = username;
    m_clientId.fill(0);
    m_rsaPriv = std::make_unique<RSAPrivateWrapper>();
    m_privateKeyRaw = m_rsaPriv->getPrivateKey();
}

void Client::completeRegistration(const std::string &username, const std::array<uint8_t, ID_SIZE> &clientId)
{
    m_username = username;
    m_clientId = clientId;
    if (!m_rsaPriv)
    {
        m_rsaPriv = std::make_unique<RSAPrivateWrapper>();
        m_privateKeyRaw = m_rsaPriv->getPrivateKey();
    }
    FileManager::saveClientData(m_username, m_clientId, m_privateKeyRaw);
}

const std::string &Client::getUsername() const
{
    return m_username;
}

const std::array<uint8_t, ID_SIZE> &Client::getClientId() const
{
    return m_clientId;
}

std::string Client::getPublicKey160() const
{
    if (!m_rsaPriv)
    {
        throw std::runtime_error("RSA private key not initialized");
    }
    char buf[PUBLIC_KEY_SIZE] = {0};
    m_rsaPriv->getPublicKey(buf, PUBLIC_KEY_SIZE);
    return std::string(buf, PUBLIC_KEY_SIZE);
}

void Client::upsertClientsList(const std::vector<ClientEntry> &entries)
{
    for (const auto &entry : entries)
    {
        std::string hexKey = FileManager::bytesToHex(entry.id);
        auto &item = m_knownClients[hexKey];
        item.id = entry.id;
        item.name = entry.name;
    }
}

void Client::setClientPublicKey(const std::array<uint8_t, ID_SIZE> &clientId, const std::string &pubKey160)
{
    if (pubKey160.size() != PUBLIC_KEY_SIZE)
    {
        throw std::runtime_error("Invalid public key length");
    }
    std::string hexKey = FileManager::bytesToHex(clientId);
    auto &item = m_knownClients[hexKey];
    item.id = clientId;
    item.publicKey160 = pubKey160;
    item.hasPublicKey = true;
}

void Client::setClientSymmetricKey(const std::array<uint8_t, ID_SIZE> &clientId,
                                   const std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> &symKey)
{
    std::string hexKey = FileManager::bytesToHex(clientId);
    auto &item = m_knownClients[hexKey];
    item.id = clientId;
    item.symmetricKey = symKey;
    item.hasSymmetricKey = true;
}

std::optional<RemoteClientInfo> Client::findClientByName(const std::string &name) const
{
    for (const auto &[_, info] : m_knownClients)
    {
        if (info.name == name)
        {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<RemoteClientInfo> Client::findClientById(const std::array<uint8_t, ID_SIZE> &id) const
{
    std::string hexKey = FileManager::bytesToHex(id);
    auto it = m_knownClients.find(hexKey);
    if (it == m_knownClients.end())
    {
        return std::nullopt;
    }
    return it->second;
}

std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> Client::generateAndStoreSymmetricKeyFor(
    const std::array<uint8_t, ID_SIZE> &targetId)
{
    std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> key{};
    AESWrapper::GenerateKey(key.data(), AESWrapper::DEFAULT_KEYLENGTH);
    setClientSymmetricKey(targetId, key);
    return key;
}

std::string Client::encryptWithPublicKey(const std::string &pubKey160, const std::string &plain) const
{
    RSAPublicWrapper rsaPub(pubKey160);
    return rsaPub.encrypt(plain);
}

std::string Client::decryptWithPrivateKey(const std::string &cipher) const
{
    if (!m_rsaPriv)
    {
        throw std::runtime_error("RSA private key not initialized");
    }
    return m_rsaPriv->decrypt(cipher);
}

std::optional<std::string> Client::encryptWithSymmetricKey(const std::array<uint8_t, ID_SIZE> &targetId,
                                                           const std::string &plain) const
{
    auto infoOpt = findClientById(targetId);
    if (!infoOpt || !infoOpt->hasSymmetricKey)
    {
        return std::nullopt;
    }
    AESWrapper aes(infoOpt->symmetricKey.data(), AESWrapper::DEFAULT_KEYLENGTH);
    return aes.encrypt(plain.data(), static_cast<unsigned int>(plain.size()));
}

std::optional<std::string> Client::decryptWithSymmetricKey(const std::array<uint8_t, ID_SIZE> &senderId,
                                                           const std::string &cipher) const
{
    auto infoOpt = findClientById(senderId);
    if (!infoOpt || !infoOpt->hasSymmetricKey)
    {
        return std::nullopt;
    }
    try
    {
        AESWrapper aes(infoOpt->symmetricKey.data(), AESWrapper::DEFAULT_KEYLENGTH);
        return aes.decrypt(cipher.data(), static_cast<unsigned int>(cipher.size()));
    }
    catch (...)
    {
        return std::nullopt;
    }
}
