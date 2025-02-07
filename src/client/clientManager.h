#include "client.h"
#include "requestHandler.h"
#include "uiManager.h"

class ClientManager {
   public:
    ClientManager();
    void run();

   private:
    void connectToServer();

    Client m_client;
    RequestHandler m_request;
    std::string m_ip;
    std::string m_port;
};