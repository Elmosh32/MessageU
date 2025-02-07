#include "requestHandler.h"

RequestHandler::RequestHandler() {
    m_connection.createConnection();
}

void RequestHandler::handleRequest(int choice) {
    switch (choice) {
        case 0:
            break;
        case 110:
            registerClient();
            break;
        case 120:
            clientsList();
            break;
        case 130:
            publicKey();
            break;
        case 140:
            paddingMessages();
            break;
        case 150:
            sendMessage();
            break;
        case 151:
            requestSymmetricKey();
            break;
        case 152:
            sendSymmetricKey();
            break;
        case 153:
            sendFile();
            break;
        default:
            std::cout << "Invalid choice" << std::endl;
    }
}

void RequestHandler::registerClient() {
    if (m_fileManager.isRegistered()) {
        std::cerr << "[ERROR] - Client already registered cannot register again" << std::endl;
        return;
    }
    std::string name;
    std::cout << "Enter your name: ";
    std::cin >> name;
    if (name.empty()) {
        std::cerr << "[ERROR] - Name cannot be empty" << std::endl;
        return;
    } else if (name.length() > 255) {
        std::cerr << "[ERROR] - Name too long" << std::endl;
        return;
    }
}
