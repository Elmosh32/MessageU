#include "clientConnection.h"

#include <iostream>
#include <stdexcept>

#include "fileManager.h"

ClientConnection::ClientConnection() : m_socket(m_io)
{
    auto [ip, port] = FileManager::getServerInfo();
    m_ip = ip;
    m_port = port;
}

ClientConnection::~ClientConnection()
{
    close();
}

void ClientConnection::connectToServer()
{
    if (m_connected)
    {
        return;
    }
    boost::asio::ip::tcp::resolver resolver(m_io);
    auto endpoints = resolver.resolve(m_ip, m_port);
    boost::asio::connect(m_socket, endpoints);
    m_connected = true;
}

bool ClientConnection::isConnected() const
{
    return m_connected && m_socket.is_open();
}

void ClientConnection::close()
{
    boost::system::error_code ec;
    if (m_socket.is_open())
    {
        m_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_both, ec);
        m_socket.close(ec);
    }
    m_connected = false;
}

void ClientConnection::sendRaw(const std::string &data)
{
    if (!isConnected())
    {
        connectToServer();
    }
    boost::asio::write(m_socket, boost::asio::buffer(data.data(), data.size()));
}

Response ClientConnection::receiveResponse()
{
    if (!isConnected())
    {
        throw std::runtime_error("Socket is not connected");
    }

    std::string headerBuf(RESPONSE_HEADER_SIZE, '\0');
    boost::asio::read(m_socket, boost::asio::buffer(headerBuf.data(), RESPONSE_HEADER_SIZE));

    uint32_t payloadSize = static_cast<uint32_t>(static_cast<uint8_t>(headerBuf[3])) |
                           (static_cast<uint32_t>(static_cast<uint8_t>(headerBuf[4])) << 8) |
                           (static_cast<uint32_t>(static_cast<uint8_t>(headerBuf[5])) << 16) |
                           (static_cast<uint32_t>(static_cast<uint8_t>(headerBuf[6])) << 24);

    std::string payloadBuf(payloadSize, '\0');
    if (payloadSize > 0)
    {
        boost::asio::read(m_socket, boost::asio::buffer(payloadBuf.data(), payloadSize));
    }

    return Response::unpackHeaderAndPayload(headerBuf, payloadBuf);
}
