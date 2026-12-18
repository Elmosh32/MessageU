#pragma once
#ifndef CLIENTCONNECTION_H
#define CLIENTCONNECTION_H

#include <boost/asio.hpp>
#include <string>

#include "protocol.h"

class ClientConnection
{
public:
    ClientConnection();
    ~ClientConnection();

    void connectToServer();
    bool isConnected() const;
    void close();

    void sendRaw(const std::string &data);
    Response receiveResponse();

private:
    boost::asio::io_context m_io;
    boost::asio::ip::tcp::socket m_socket;
    std::string m_ip;
    std::string m_port;
    bool m_connected = false;
};

#endif // CLIENTCONNECTION_H
