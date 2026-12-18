# MessageU — End-to-End Encrypted Messaging System

MessageU is a client-server messaging system implementing a custom little-endian binary protocol over TCP. The server is written in Python with SQLite persistence, and the interactive console client is written in C++17 using Boost.Asio and Crypto++.

---

## Architecture & Protocol

* **Server (`Python 3`)**
  * Multithreaded TCP server (`server.py`, `protocol.py`, `db_manager.py`).
  * Reads its listening port from `myport.info` (defaults to `1357` if the file is missing or invalid).
  * Persists registered users and pending messages in SQLite (`defensive.db`) using the `clients` and `messages` tables.
* **Client (`C++17`)**
  * Modular console client (`clientManager`, `requestHandler`, `uiManager`, `client`, `clientConnection`, `fileManager`, `protocol`).
  * Uses `Boost.Asio` for TCP networking and `Crypto++` wrappers (`AESWrapper`, `RSAWrapper`, `Base64Wrapper`) for encryption, decryption, and key management.
  * Stores its local identity (`my.info`: username, hex UUID, and Base64-encoded private key) in the working directory.
* **Binary Protocol (Little-Endian)**
  * **Request Header (23 bytes):** `Client ID` (16B) + `Version` (1B) + `Code` (2B `uint16`) + `Payload Size` (4B `uint32`).
  * **Response Header (7 bytes):** `Version` (1B) + `Code` (2B `uint16`) + `Payload Size` (4B `uint32`).
  * **Supported Codes:**
    * Requests: `600` (Register), `601` (Users List), `602` (Get Public Key), `603` (Send Message), `604` (Get Pending Messages).
    * Responses: `2100` (Registration Success), `2101` (Users List), `2102` (Public Key), `2103` (Message Sent), `2104` (Pending Messages), `9000` (General Error).
* **Cryptography**
  * **RSA-1024** (`160`-byte X.509 public key) for securely exchanging symmetric keys.
  * **AES-128-CBC** for encrypting text messages and file transfers.
  * **Base64** encoding/decoding for persisting the client's RSA private key in `my.info`.

---

## Prerequisites & Dependencies

* **Python 3.x** (uses standard library modules: `socket`, `struct`, `sqlite3`, `threading`, `uuid`).
* **MSYS2 (`UCRT64`)** with `g++` supporting **C++17**.
* **Boost** (`Boost.Asio` headers) and `ws2_32` on Windows.
* **Crypto++** (`libcryptopp` headers and library).
  * Note: `-mrdrnd` may be required at compile time when using `_rdrand32_step` in `AESWrapper::GenerateKey`.

---

## Setup & Running

### 1. Start the Server

Create a `myport.info` file in the server directory containing the desired port (for example, `50160`), then run:

```bash
python server.py
```

If `myport.info` does not exist, the server falls back to default port `1357`.

### 2. Build the Client (MSYS2 UCRT64)

Make sure any example `main()` from the Crypto++ wrapper sample files is excluded from the build, then compile from `src/client`:

```bash
g++ -std=c++17 -Wall -Wextra -mrdrnd \
  clientManager.cpp requestHandler.cpp uiManager.cpp client.cpp clientConnection.cpp fileManager.cpp protocol.cpp \
  security/AESWrapper.cpp security/Base64Wrapper.cpp security/RSAWrapper.cpp \
  -IC:/msys64/ucrt64/include -IC:/msys64/ucrt64/include/cryptopp \
  -LC:/msys64/ucrt64/lib \
  -o messageu_client.exe -lcryptopp -lws2_32
```

### 3. Run One or More Clients

Because each client instance reads and writes `my.info` in its current working directory, run each client from a **separate folder** containing:

* `messageu_client.exe`
* `server.info` (format: `IP:PORT`, e.g. `127.0.0.1:50160`)

Start the client:

```bash
./messageu_client.exe
```

---

## Client Menu Options

| Code | Action | Description |
| :--- | :--- | :--- |
| `110` | Register | Generates an RSA-1024 key pair, registers with the server (`600`), and saves `my.info`. |
| `120` | Request clients list | Fetches registered users from the server (`601`) and updates the local cache. |
| `130` | Request public key | Retrieves a target user's 160-byte RSA public key (`602`). |
| `140` | Request waiting messages | Pulls pending messages (`604`), decrypts keys/messages/files, and displays them. |
| `150` | Send a text message | Encrypts and sends a text message (`603`, type `3`) using the shared AES-128 key. |
| `151` | Request symmetric key | Sends a symmetric key request (`603`, type `1`). |
| `152` | Send your symmetric key | Generates a 16-byte AES key, encrypts it with the target's RSA public key, and sends it (`603`, type `2`). |
| `153` | Send a file | Reads a local file (ASCII path), encrypts it with AES-128-CBC, and sends it (`603`, type `4`). |
| `0` | Exit client | Closes the connection and exits cleanly. |

---

## Typical End-to-End Flow

1. Start `server.py`.
2. Open two separate client folders (`run_alice` and `run_bob`), each with `messageu_client.exe` and `server.info`.
3. Register both clients (`110`).
4. On **Alice**: run `120` (refresh users list), `130` for `bob` (get Bob's public key), and `151` for `bob` (request a symmetric key).
5. On **Bob**: run `140` (receive the request), then `120` -> `130` for `alice` -> `152` for `alice` (send encrypted symmetric key).
6. On **Alice**: run `140` (receive the symmetric key).
7. Send encrypted text messages (`150`) or files (`153`) and pull them with `140`.

---

## Notes & Known Limitations

* **Session-Scoped Keys:** Remote client metadata and symmetric AES keys are stored in memory (RAM) for the active session. After restarting a client, re-exchange symmetric keys to decrypt newly sent messages (older messages encrypted with a previous in-memory key cannot be decrypted after restart).
* **Fixed IV:** The provided `AESWrapper` uses a zeroed IV (`{0}`) as part of the original academic wrapper specification; for production use, a unique random IV should be generated per message.