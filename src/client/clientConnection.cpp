#include "clientConnection.h"

ClientConnection::ClientConnection() : m_socket(m_io), m_resolver(m_io) {
    auto [ip, port] = m_fileManager.get_server_info();
    m_ip = ip;
    m_port = port;
}

void ClientConnection::createConnection() {
    try {
        std::cout << "Connecting to " << m_ip << ":" << m_port << std::endl;
        boost::asio::connect(m_socket, m_resolver.resolve(m_ip, m_port));
        std::cout << "Connected to server" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error connecting to server: " << e.what() << std::endl;
    }
}

/*
    boost::asio::io_context io_context;
tcp::socket s(io_context);
tcp::resolver resolver(io_context);
std::cout << "Connecting to " << ip << ":" << port << std::endl;
boost::asio::connect(s, resolver.resolve(ip, port));
int max_length = 1042;
char request[max_length];
std::cout << "Enter message: ";
std::cin.getline(request, max_length);
boost::asio::write(s, boost::asio::buffer(request,
                                          max_length));
*/