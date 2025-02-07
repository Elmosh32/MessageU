#include <boost/asio.hpp>
#include <fstream>
#include <iostream>

#include "fileManager.h"

using boost::asio::ip::tcp;

class ClientConnection {
   public:
    ClientConnection();
    void createConnection();

   private:
    FileManager m_fileManager;
    std::string m_ip;
    std::string m_port;
    boost::asio::io_context m_io;
    boost::asio::ip::tcp::socket m_socket;
    boost::asio::ip::tcp::resolver m_resolver;
};