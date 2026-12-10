#pragma once
#ifndef CLIENT_H
#define CLIENT_H

#include <stdlib.h>

#include <boost/asio.hpp>
// #include <boost/uuid/uuid.hpp>     // uuid class
// #include <boost/uuid/uuid_io.hpp>  // streaming operators etc.
#include <cstdint>
#include <fstream>
#include <iostream>

#include "./security/AESWrapper.h"
#include "./security/Base64Wrapper.h"
#include "./security/RSAWrapper.h"
// #include "fileManager.h"

class Client {
   public:
    Client();
    void acceptServerConnection();
    void handleRequest();
    void createRsaPair();
    void createSymmetricKey();
    void updateClientInfo(std::string a_clientName, std::string a_clientId);

    std::string getClientPublicKey() const;
    std::string getClientPrivateKey() const;
    std::string getClientSymmetricKey() const;

   private:
    std::string base64_encode(const std::string& data) const;

    // FileManager m_fileManager;
    // boost::uuids::uuid m_clientUuid;
    std::string m_clientUuid;
    // std::vector<uint8_t> m_clientUuid;
    std::string m_clientName;
    // std::vector<uint8_t> m_privateKey;
    std::string m_privateKey;
    std::string m_publicKey;

    std::string m_clientPublicKey;
    std::string m_clientSymmetricKey;
    std::string m_serverPublicKey;
    std::string m_serverSymmetricKey;

    boost::asio::io_context m_io;

    std::string m_serverIp;
    uint16_t m_serverPort;
    std::string m_clientIp;
    uint16_t m_clientPort;
};

#endif  // CLIENT_H