#include "client.h"

Client::Client() {
    createRsaPair();
    // if (m_fileManager.isRegistered()) {
    //     parseInfoFile(ME_INFO);
    //     privateKey = Base64Wrapper::decode(base64Pivatekey);
    //     rsapriv = new RSAPrivateWrapper(privateKey);
    //     rsapriv->getPublicKey(publicKey.data(), PUB_KEY_SIZE);
    //     rsapub = new RSAPublicWrapper(publicKey.data(), PUB_KEY_SIZE);
    //     std::cout << "Client's username: " << username << std::endl;
    // } else {
    //     rsapriv = new RSAPrivateWrapper();
    //     privateKey = rsapriv->getPrivateKey();
    //     base64Pivatekey = Base64Wrapper::encode(privateKey);
    //     rsapriv->getPublicKey(publicKey.data(), PUB_KEY_SIZE);
    //     rsapub = new RSAPublicWrapper(publicKey.data(), PUB_KEY_SIZE);
    // }
}

void Client::createRsaPair() {
    RSAPrivateWrapper pw;
    m_privateKey = pw.getPrivateKey();
    m_publicKey = pw.getPublicKey();
}

std::string Client::getClientPublicKey() const {
    return base64_encode(m_publicKey);
}

std::string Client::getClientPrivateKey() const {
    return base64_encode(m_privateKey);
}

std::string Client::base64_encode(const std::string& data) const {
    std::string encoded;
    CryptoPP::StringSource ss(data, true, new CryptoPP::Base64Encoder(new CryptoPP::StringSink(encoded), false));
    return encoded;
}

void Client::updateClientInfo(std::string a_clientName, std::string a_clientId) {
    m_clientName = a_clientName;
    // m_clientUuid =
    // m_clientUuid = a_clientId;
}