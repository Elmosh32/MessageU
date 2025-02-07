#include "fileManager.h"

std::pair<std::string, std::string> FileManager::get_server_info() {
    std::ifstream file(SERVER_INFO_FILE_NAME);
    if (!file.is_open()) {
        std::cerr << "Could not open file server.info" << std::endl;
        exit(1);
    }
    std::string ip, port;
    std::getline(file, ip, ':');
    std::getline(file, port);
    return {ip, port};
}

bool FileManager::isRegistered() {
    if (!std::filesystem::exists(USER_DATA_FILE_NAME)) {
        return false;
    }
    return true;
}

void Client::getClientData() {
    std::string line = "";
    // change it to my function
    std::ifstream f = openInFile(filename);

    try {
        // client username
        std::getline(f, line);
        if (line.size() == 0 && line.size() > MAX_ALLOWED_USERNAME)
            throw std::exception();
        username = line;

        // cpoy client id
        std::getline(f, line);
        if (line.size() == 0 && line.size() > (UUID_SIZE * 2))
            throw std::exception();

        // convert from hex string to bytes
        ascii2HexBytes(clientID.data(), line, UUID_SIZE);

        // copy private key base64 encoded
        while (std::getline(f, line))
            base64Pivatekey += line;  // does not include whitespace character
    } catch (const std::exception&) {
        f.close();
        throw std::exception("Error reading client's info file");
    }
    f.close();
}

bool FileManager::fileExists(const std::string& a_filename) {
}
