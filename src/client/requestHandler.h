#include <iostream>

#include "clientConnection.h"
#include "fileManager.h"
#include "protocol.h"

class RequestHandler {
   public:
    RequestHandler();
    RequestHandler(boost::asio::ip::tcp::socket socket);
    RequestHandler(std::string ip, std::string port);
    void handleRequest(int choice);

   private:
    ClientConnection m_connection;
    FileManager m_fileManager;

    void registerClient();
    void loginClient();
    void clientsList();
    void publicKey();
    void paddingMessages();
    void sendMessage();
    void requestSymmetricKey();
    void sendSymmetricKey();
    void sendFile();
};