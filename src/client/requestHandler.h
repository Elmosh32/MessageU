#pragma once
#ifndef REQUESTHANDLER_H
#define REQUESTHANDLER_H

#include <string>

#include "client.h"
#include "clientConnection.h"

class RequestHandler
{
public:
    RequestHandler();

    void handleChoice(int choice, bool &shouldExit);

private:
    Client m_client;
    ClientConnection m_connection;

    void handleRegister();
    void handleClientsList();
    void handlePublicKey();
    void handleWaitingMessages();
    void handleSendTextMessage();
    void handleRequestSymmetricKey();
    void handleSendSymmetricKey();
    void handleSendFile();
    void handleExit(bool &shouldExit);
};

#endif // REQUESTHANDLER_H
