#include "clientManager.h"

ClientManager::ClientManager() {
    run();
}

void ClientManager::run() {
    while (true) {
        printMenu();
        int choice;
        std::cin >> choice;
        m_request.handleRequest(choice);
        std::cin.ignore();
    }
}
