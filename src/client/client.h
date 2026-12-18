#pragma once
#ifndef CLIENT_H
#define CLIENT_H

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "fileManager.h"
#include "protocol.h"
#include "security/AESWrapper.h"
#include "security/RSAWrapper.h"

struct RemoteClientInfo
{
    std::array<uint8_t, ID_SIZE> id{};
    std::string name;
    bool hasPublicKey = false;
    std::string publicKey160;
    bool hasSymmetricKey = false;
    std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> symmetricKey{};
};

class Client
{
public:
    Client();

    bool isRegistered() const;
    void ensureLoadedFromDisk();

    void prepareNewRegistration(const std::string &username);
    void completeRegistration(const std::string &username, const std::array<uint8_t, ID_SIZE> &clientId);

    const std::string &getUsername() const;
    const std::array<uint8_t, ID_SIZE> &getClientId() const;
    std::string getPublicKey160() const;

    void upsertClientsList(const std::vector<ClientEntry> &entries);
    void setClientPublicKey(const std::array<uint8_t, ID_SIZE> &clientId, const std::string &pubKey160);
    void setClientSymmetricKey(const std::array<uint8_t, ID_SIZE> &clientId,
                               const std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> &symKey);

    std::optional<RemoteClientInfo> findClientByName(const std::string &name) const;
    std::optional<RemoteClientInfo> findClientById(const std::array<uint8_t, ID_SIZE> &id) const;

    std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> generateAndStoreSymmetricKeyFor(
        const std::array<uint8_t, ID_SIZE> &targetId);

    std::string encryptWithPublicKey(const std::string &pubKey160, const std::string &plain) const;
    std::string decryptWithPrivateKey(const std::string &cipher) const;

    std::optional<std::string> encryptWithSymmetricKey(const std::array<uint8_t, ID_SIZE> &targetId,
                                                       const std::string &plain) const;
    std::optional<std::string> decryptWithSymmetricKey(const std::array<uint8_t, ID_SIZE> &senderId,
                                                       const std::string &cipher) const;

private:
    std::string m_username;
    std::array<uint8_t, ID_SIZE> m_clientId{};
    std::string m_privateKeyRaw;
    std::unique_ptr<RSAPrivateWrapper> m_rsaPriv;

    // Keyed by hex(clientId)
    std::map<std::string, RemoteClientInfo> m_knownClients;
};

#endif // CLIENT_H
