#include <stdlib.h>

#include <boost/asio.hpp>
#include <boost/uuid/uuid.hpp>     // uuid class
#include <boost/uuid/uuid_io.hpp>  // streaming operators etc.
#include <cstdint>
#include <fstream>
#include <iostream>

#include "./security/AESWrapper.h"
#include "./security/Base64Wrapper.h"
#include "./security/RSAWrapper.h"
#include "fileManager.h"

class Client {
   public:
    Client();
    void acceptServerConnection();
    void handleRequest();

   private:
    FileManager m_fileManager;
    boost::uuids::uuid m_clientUuid;
    // std::vector<uint8_t> m_clientUuid;
    std::string m_clientName;
    std::vector<uint8_t> m_privateKey;

    boost::asio::io_context m_io;
    boost::asio::ip::tcp::socket m_socket;
    boost::asio::ip::tcp::resolver m_resolver;
    boost::asio::ip::tcp::resolver::results_type m_endpoints;
    std::string m_serverIp;
    uint16_t m_serverPort;
    std::string m_clientIp;
    uint16_t m_clientPort;
    std::string m_clientPublicKey;
    std::string m_clientSymmetricKey;
    std::string m_serverPublicKey;
    std::string m_serverSymmetricKey;
};
