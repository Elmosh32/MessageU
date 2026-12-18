#include "clientManager.h"
#include "uiManager.h"

#include <csignal>
#include <iostream>
#include <limits>

namespace
{
    volatile sig_atomic_t g_interrupted = 0;

    void onSigInt(int)
    {
        g_interrupted = 1;
    }
} // namespace

ClientManager::ClientManager() : m_shouldExit(false) {}

void ClientManager::run()
{
    while (!m_shouldExit && !g_interrupted)
    {
        printMenu();
        int choice = -1;
        if (!(std::cin >> choice))
        {
            if (std::cin.eof() || g_interrupted)
            {
                break;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice\n";
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        m_requestHandler.handleChoice(choice, m_shouldExit);
    }
}

int main()
{
    std::signal(SIGINT, onSigInt);
    try
    {
        ClientManager manager;
        manager.run();
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[FATAL] " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
