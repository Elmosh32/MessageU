#include "clientConnection.h"

#include <iomanip>  // std::hex, std::setfill, std::setw

ClientConnection::ClientConnection() : m_socket(m_io), m_resolver(m_io) {
    auto [ip, port] = m_fileManager.get_server_info();
    m_ip = ip;
    m_port = port;
}


void ClientConnection::createConnection() {
    try {
        std::cout << "Connecting to " << m_ip << ":" << m_port << std::endl;
        boost::asio::connect(m_socket, m_resolver.resolve(m_ip, m_port));
        std::cout << "Connected to server" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error connecting to server: " << e.what() << std::endl;
    }
}

void ClientConnection::sendMessage(const std::string a_data) {
    try {
        boost::asio::write(m_socket, boost::asio::buffer(a_data, a_data.size()));
        std::cout << "Message sent" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error sending message: " << e.what() << std::endl;
    }
}

std::string toHex(const std::vector<uint8_t>& data) {
    std::ostringstream oss;
    for (uint8_t byte : data) {
        oss << std::hex << std::setfill('0') << std::setw(2) << (int)byte;
    }
    return oss.str();
}

Response ClientConnection::receiveMessage() {
    try {
        // שלב 1: קריאת Header (7 בתים)
        uint8_t version;
        uint16_t code;
        uint32_t payload_size;

        boost::asio::read(m_socket, boost::asio::buffer(&version, sizeof(version)));
        boost::asio::read(m_socket, boost::asio::buffer(&code, sizeof(code)));
        boost::asio::read(m_socket, boost::asio::buffer(&payload_size, sizeof(payload_size)));

        code = ntohs(code);  // המרת Endianness
        payload_size = ntohl(payload_size);

        std::cout << "Version: " << (int)version << ", Code: " << code << ", Payload size: " << payload_size << std::endl;

        // שלב 2: קריאת ה-Payload (User ID)
        std::vector<uint8_t> buffer(payload_size);
        boost::asio::read(m_socket, boost::asio::buffer(buffer.data(), payload_size));

        // ✅ המרת User ID למחרוזת קריאה
        std::string user_id_hex = toHex(buffer);
        std::cout << "User ID (hex): " << user_id_hex << std::endl;

        return Response(version, code, payload_size, user_id_hex);

    } catch (const std::exception& e) {
        std::cerr << "Error receiving message: " << e.what() << std::endl;
        return Response(0, 0, 0, "");
    }
}

/*
boost::asio::io_context io_context;
tcp::socket s(io_context);
tcp::resolver resolver(io_context);
std::cout << "Connecting to " << ip << ":" << port << std::endl;
boost::asio::connect(s, resolver.resolve(ip, port));
int max_length = 1042;
char request[max_length];
std::cout << "Enter message: ";
std::cin.getline(request, max_length);
boost::asio::write(s, boost::asio::buffer(request,
                                    max_length));
*/