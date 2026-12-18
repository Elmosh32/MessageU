#pragma once
#ifndef CLIENTMANAGER_H
#define CLIENTMANAGER_H

#include "requestHandler.h"

class ClientManager
{
public:
    ClientManager();
    void run();

private:
    RequestHandler m_requestHandler;
    bool m_shouldExit = false;
};

#endif // CLIENTMANAGER_H
