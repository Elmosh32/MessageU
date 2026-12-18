#include "requestHandler.h"

#include <iostream>
#include <limits>
#include <sstream>

namespace
{

    std::string promptLine(const std::string &prompt)
    {
        std::cout << prompt;
        std::string line;
        std::getline(std::cin, line);
        while (line.empty() && std::cin.good())
        {
            std::getline(std::cin, line);
        }
        return line;
    }

    std::string resolveSenderDisplayName(const Client &client, const std::array<uint8_t, ID_SIZE> &senderId)
    {
        auto info = client.findClientById(senderId);
        if (info && !info->name.empty())
        {
            return info->name;
        }
        return FileManager::bytesToHex(senderId);
    }

} // namespace

RequestHandler::RequestHandler()
{
    try
    {
        m_connection.connectToServer();
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[ERROR] Initial connection failed: " << ex.what() << "\n";
    }
}

void RequestHandler::handleChoice(int choice, bool &shouldExit)
{
    try
    {
        m_client.ensureLoadedFromDisk();
    }
    catch (...)
    {
        // Ignore if not yet registered
    }

    try
    {
        switch (choice)
        {
        case 110:
            handleRegister();
            break;
        case 120:
            handleClientsList();
            break;
        case 130:
            handlePublicKey();
            break;
        case 140:
            handleWaitingMessages();
            break;
        case 150:
            handleSendTextMessage();
            break;
        case 151:
            handleRequestSymmetricKey();
            break;
        case 152:
            handleSendSymmetricKey();
            break;
        case 153:
            handleSendFile();
            break;
        case 0:
            handleExit(shouldExit);
            break;
        default:
            std::cout << "Invalid choice\n";
            break;
        }
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[ERROR] " << ex.what() << "\n";
    }
}

void RequestHandler::handleRegister()
{
    if (m_client.isRegistered())
    {
        std::cout << "[ERROR] Client is already registered\n";
        return;
    }

    std::string username = promptLine("Enter username: ");
    if (username.empty() || username.size() >= MAX_USERNAME_SIZE || !FileManager::isPureAscii(username))
    {
        std::cout << "[ERROR] Invalid username\n";
        return;
    }

    m_client.prepareNewRegistration(username);
    std::string payload = Request::buildRegisterPayload(username, m_client.getPublicKey160());
    std::array<uint8_t, ID_SIZE> emptyId{};
    Request req(RequestCode::Register, emptyId, payload, 2);

    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() ||
        resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::RegistrationSuccess) ||
        resp.getPayload().size() != ID_SIZE)
    {
        std::cout << "server responded with an error\n";
        return;
    }

    std::array<uint8_t, ID_SIZE> assignedId{};
    std::memcpy(assignedId.data(), resp.getPayload().data(), ID_SIZE);
    m_client.completeRegistration(username, assignedId);
    std::cout << "Registered successfully. Client ID: " << FileManager::bytesToHex(assignedId) << "\n";
}

void RequestHandler::handleClientsList()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    Request req(RequestCode::UsersList, m_client.getClientId(), "", 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::UsersList))
    {
        std::cout << "server responded with an error\n";
        return;
    }

    auto clients = resp.parseUsersList();
    m_client.upsertClientsList(clients);

    std::cout << "Clients list:\n";
    for (const auto &c : clients)
    {
        std::cout << " - " << c.name << "\n";
    }
}

void RequestHandler::handlePublicKey()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    std::string targetName = promptLine("Enter target username: ");
    auto targetOpt = m_client.findClientByName(targetName);
    if (!targetOpt)
    {
        std::cout << "[ERROR] Client not found in local list. Run 120 first.\n";
        return;
    }

    std::string payload = Request::buildClientIdPayload(targetOpt->id);
    Request req(RequestCode::GetUserPublicKey, m_client.getClientId(), payload, 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::PublicKey))
    {
        std::cout << "server responded with an error\n";
        return;
    }

    auto [respId, pubKey] = resp.parsePublicKey();
    m_client.setClientPublicKey(respId, pubKey);
    std::cout << "Public key received for " << targetName << "\n";
}

void RequestHandler::handleWaitingMessages()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    Request req(RequestCode::GetPendingMessages, m_client.getClientId(), "", 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::PendingMessages))
    {
        std::cout << "server responded with an error\n";
        return;
    }

    auto msgs = resp.parsePendingMessages();
    for (const auto &msg : msgs)
    {
        std::string senderName = resolveSenderDisplayName(m_client, msg.fromClientId);
        std::string displayContent;

        if (msg.messageType == static_cast<uint8_t>(MessageType::SymmetricKeyRequest))
        {
            displayContent = "Request for symmetric key";
        }
        else if (msg.messageType == static_cast<uint8_t>(MessageType::SymmetricKeySend))
        {
            try
            {
                std::string rawSymKey = m_client.decryptWithPrivateKey(msg.content);
                if (rawSymKey.size() == AESWrapper::DEFAULT_KEYLENGTH)
                {
                    std::array<uint8_t, AESWrapper::DEFAULT_KEYLENGTH> sym{};
                    std::memcpy(sym.data(), rawSymKey.data(), sym.size());
                    m_client.setClientSymmetricKey(msg.fromClientId, sym);
                    displayContent = "symmetric key received";
                }
                else
                {
                    displayContent = "can't decrypt message";
                }
            }
            catch (...)
            {
                displayContent = "can't decrypt message";
            }
        }
        else if (msg.messageType == static_cast<uint8_t>(MessageType::TextMessage))
        {
            auto plainOpt = m_client.decryptWithSymmetricKey(msg.fromClientId, msg.content);
            displayContent = plainOpt.has_value() ? *plainOpt : "can't decrypt message";
        }
        else if (msg.messageType == static_cast<uint8_t>(MessageType::FileMessage))
        {
            auto plainOpt = m_client.decryptWithSymmetricKey(msg.fromClientId, msg.content);
            if (!plainOpt.has_value())
            {
                displayContent = "can't decrypt message";
            }
            else
            {
                displayContent = FileManager::writeTempFile(*plainOpt);
            }
        }
        else
        {
            displayContent = "can't decrypt message";
        }

        std::cout << "From: " << senderName << "\n"
                  << "Content:\n"
                  << displayContent << "\n"
                  << "-----<EOM>-----\n\n";
    }
}

void RequestHandler::handleSendTextMessage()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    std::string targetName = promptLine("Enter target username: ");
    auto targetOpt = m_client.findClientByName(targetName);
    if (!targetOpt)
    {
        std::cout << "[ERROR] Unknown target client. Run 120 first.\n";
        return;
    }

    std::string text = promptLine("Enter message text: ");
    auto cipherOpt = m_client.encryptWithSymmetricKey(targetOpt->id, text);
    if (!cipherOpt.has_value())
    {
        std::cout << "[ERROR] No symmetric key available for " << targetName << "\n";
        return;
    }

    std::string payload = Request::buildSendMessagePayload(targetOpt->id, MessageType::TextMessage, *cipherOpt);
    Request req(RequestCode::SendMsg, m_client.getClientId(), payload, 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::MessageSent))
    {
        std::cout << "server responded with an error\n";
        return;
    }
    std::cout << "Message sent.\n";
}

void RequestHandler::handleRequestSymmetricKey()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    std::string targetName = promptLine("Enter target username: ");
    auto targetOpt = m_client.findClientByName(targetName);
    if (!targetOpt)
    {
        std::cout << "[ERROR] Unknown target client. Run 120 first.\n";
        return;
    }

    std::string payload = Request::buildSendMessagePayload(targetOpt->id, MessageType::SymmetricKeyRequest, "");
    Request req(RequestCode::SendMsg, m_client.getClientId(), payload, 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::MessageSent))
    {
        std::cout << "server responded with an error\n";
        return;
    }
    std::cout << "Symmetric key request sent.\n";
}

void RequestHandler::handleSendSymmetricKey()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    std::string targetName = promptLine("Enter target username: ");
    auto targetOpt = m_client.findClientByName(targetName);
    if (!targetOpt || !targetOpt->hasPublicKey)
    {
        std::cout << "[ERROR] Target public key not found. Run 120 and 130 first.\n";
        return;
    }

    auto symKey = m_client.generateAndStoreSymmetricKeyFor(targetOpt->id);
    std::string symStr(reinterpret_cast<const char *>(symKey.data()), symKey.size());
    std::string encryptedKey = m_client.encryptWithPublicKey(targetOpt->publicKey160, symStr);

    std::string payload = Request::buildSendMessagePayload(targetOpt->id, MessageType::SymmetricKeySend, encryptedKey);
    Request req(RequestCode::SendMsg, m_client.getClientId(), payload, 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::MessageSent))
    {
        std::cout << "server responded with an error\n";
        return;
    }
    std::cout << "Symmetric key sent.\n";
}

void RequestHandler::handleSendFile()
{
    if (!m_client.isRegistered())
    {
        std::cout << "[ERROR] Please register first (110)\n";
        return;
    }

    std::string targetName = promptLine("Enter target username: ");
    auto targetOpt = m_client.findClientByName(targetName);
    if (!targetOpt)
    {
        std::cout << "[ERROR] Unknown target client. Run 120 first.\n";
        return;
    }

    std::string filePath = promptLine("Enter full file path (ASCII): ");
    std::string fileData;
    if (!FileManager::readBinaryFile(filePath, fileData))
    {
        std::cout << "file not found\n";
        return;
    }

    auto cipherOpt = m_client.encryptWithSymmetricKey(targetOpt->id, fileData);
    if (!cipherOpt.has_value())
    {
        std::cout << "[ERROR] No symmetric key available for " << targetName << "\n";
        return;
    }

    std::string payload = Request::buildSendMessagePayload(targetOpt->id, MessageType::FileMessage, *cipherOpt);
    Request req(RequestCode::SendMsg, m_client.getClientId(), payload, 2);
    m_connection.sendRaw(req.pack());
    Response resp = m_connection.receiveResponse();

    if (!resp.responseIsValid() || resp.getResponseCode() != static_cast<uint16_t>(ResponseCode::MessageSent))
    {
        std::cout << "server responded with an error\n";
        return;
    }
    std::cout << "File sent.\n";
}

void RequestHandler::handleExit(bool &shouldExit)
{
    m_connection.close();
    std::cout << "Goodbye!\n";
    shouldExit = true;
}
