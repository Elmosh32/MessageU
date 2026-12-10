#pragma once
#ifndef CLIENTCONNECTION_H
#define CLIENTCONNECTION_H

#include <boost/asio.hpp>
// #include <boost/asio/buffer.hpp>
#include <chrono>  // For chrono::seconds
#include <csignal>
#include <cstdio>  // For remove function
#include <iostream>
#include <thread>  // For sleep_for

#include "fileManager.h"
#include "protocol.h"

using boost::asio::ip::tcp;

class ClientConnection {
   public:
    ClientConnection();
    // ~ClientConnection(); // add to the cpp file // when dctor activated close the connection if is active
    void createConnection();
    void sendMessage(const std::string a_data);
    // recieveMessage - read from socket and return the message as string
    Response receiveMessage();

   private:
    FileManager m_fileManager;
    std::string m_ip;
    std::string m_port;
    boost::asio::io_context m_io;
    boost::asio::ip::tcp::socket m_socket;
    boost::asio::ip::tcp::resolver m_resolver;
};

#endif