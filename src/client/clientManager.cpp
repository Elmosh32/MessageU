#include "clientManager.h"

#include <csignal>
#include <cstdio>  // For remove function
#include <iostream>

bool closeChat = false;

ClientManager::ClientManager() {
    m_closeChat = false;
    run();
}

void ClientManager::run() {
    while (!closeChat) {
        printMenu();
        int choice;
        std::cin >> choice;
        m_request.handleRequest(choice);
        std::cin.ignore();
    }
}

void signalHandler(int signum) {
    std::cout << "Interrupt signal (" << signum << ") received.\n";
    // Delete the file
    FileManager fm;
    if (fm.deleteUserData()) {
        std::cout << "File deleted successfully.\n";
    } else {
        std::cerr << "Error deleting file.\n";
    }
    // Terminate the program
    closeChat = true;
}

int main() {
    // Register signal handler
    signal(SIGINT, signalHandler);

    ClientManager clientManager;
    return 0;
}