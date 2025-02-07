#include "client.h"

Client::Client() {
    if (m_fileManager.isRegistered()) {
        parseInfoFile(ME_INFO);
        privateKey = Base64Wrapper::decode(base64Pivatekey);
        rsapriv = new RSAPrivateWrapper(privateKey);
        rsapriv->getPublicKey(publicKey.data(), PUB_KEY_SIZE);
        rsapub = new RSAPublicWrapper(publicKey.data(), PUB_KEY_SIZE);
        std::cout << "Client's username: " << username << std::endl;
    } else {
        rsapriv = new RSAPrivateWrapper();
        privateKey = rsapriv->getPrivateKey();
        base64Pivatekey = Base64Wrapper::encode(privateKey);
        rsapriv->getPublicKey(publicKey.data(), PUB_KEY_SIZE);
        rsapub = new RSAPublicWrapper(publicKey.data(), PUB_KEY_SIZE);
    }
}
