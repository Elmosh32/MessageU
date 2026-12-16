# MessageU

MessageU is an academic client-server messaging project developed as part of a Computer Science course/project.

The project consists of a C++ client and a Python server communicating over TCP sockets using a custom binary message protocol. The server uses SQLite to store registered users and pending messages. The client also includes cryptographic wrapper classes for RSA, AES and Base64 operations.

> **Project Status:** Work in Progress. Several client request handlers are not yet implemented. The complete messaging workflow has not been verified.

## Technologies

- C++
- Python 3
- TCP Sockets
- Boost.Asio
- SQLite
- Crypto++
- RSA, AES and Base64
- Custom Binary Communication Protocol

## Project Structure

```text
MessageU/
├── README.md
├── .gitignore
└── src/
    ├── client/
    │   ├── security/
    │   ├── client.cpp
    │   ├── clientConnection.cpp
    │   ├── clientManager.cpp
    │   ├── protocol.cpp
    │   └── requestHandler.cpp
    └── server/
        ├── server.py
        ├── protocol.py
        ├── db_manager.py
        ├── registered_users.py
        └── pending_messages.py
```

## Requirements

### Server
- Python 3.10+
- SQLite (included in Python standard library)

### Client
- Windows 10/11
- Visual Studio 2022 Build Tools
- C++17-compatible compiler
- Boost libraries (Boost.Asio)
- Crypto++ library
- Windows SDK

## Running the Server

Open a terminal in VS Code:

```powershell
cd src/server
py -3 server.py
```

The server reads its port from `myport.info`. If unavailable, the current implementation falls back to port `1234`.

## Building the Client

The C++ client requires Boost.Asio and Crypto++.

Configure the compiler include directories and linker settings according to your local Boost and Crypto++ installation.

A portable CMake build configuration has not yet been provided.

## Current Development Status

- TCP client-server communication structure.
- Custom request and response protocol.
- Client registration flow.
- SQLite user and pending-message storage.
- RSA, AES and Base64 wrapper implementations.
- Additional request handlers are still under development.

## Security Notes

The cryptographic components are part of an educational implementation and have not undergone a security audit.

The current AES wrapper uses a fixed initialization vector, which is not suitable for production cryptography. Private client key material is also stored locally and requires appropriate protection.

## Academic Project

This repository contains an academic/learning project developed for educational purposes. It is not intended for production use.
