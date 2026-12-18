import os
import socket
import struct
import threading

from db_manager import DbManager, SERVER_VERSION
from protocol import (
    ClientRequestCodes,
    ID_SIZE,
    MessageTypes,
    NAME_SIZE,
    PUBLIC_KEY_SIZE,
    decode_request,
    encode_general_error_response,
    encode_message_sent_response,
    encode_pending_messages_response,
    encode_public_key_response,
    encode_registration_success_response,
    encode_users_list_response,
    unpack_fixed_ascii_name,
)

DEFAULT_PORT = 1357
PORT_FILE = "myport.info"


def get_port_from_file(filename: str = PORT_FILE) -> int:
    try:
        with open(filename, "r", encoding="ascii") as f:
            raw = f.read().strip()
        port = int(raw)
        if not (1 <= port <= 65535):
            raise ValueError("Port out of valid range")
        return port
    except FileNotFoundError:
        print(f"[WARNING] {filename} not found. Using default port {DEFAULT_PORT}.")
        return DEFAULT_PORT
    except Exception as exc:
        print(f"[WARNING] Invalid port in {filename} ({exc}). Using default port {DEFAULT_PORT}.")
        return DEFAULT_PORT


class MessageUServer:
    def __init__(self, host: str, port: int, backlog: int = 20):
        self.host = host
        self.port = port
        self.backlog = backlog
        self.db = DbManager()
        self._stop_event = threading.Event()
        self._client_threads: list[threading.Thread] = []
        self._lock = threading.Lock()

        self.server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.server_socket.bind((self.host, self.port))
        self.server_socket.listen(self.backlog)
        self.server_socket.settimeout(1.0)

    def _send_response(self, conn: socket.socket, data: bytes) -> None:
        with self._lock:
            conn.sendall(data)

    def _handle_register(self, conn: socket.socket, payload: bytes) -> None:
        expected_len = NAME_SIZE + PUBLIC_KEY_SIZE
        if len(payload) != expected_len:
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return

        raw_name = payload[:NAME_SIZE]
        public_key = payload[NAME_SIZE:]
        try:
            user_name = unpack_fixed_ascii_name(raw_name)
            client_id = self.db.register_client(user_name, public_key)
            response = encode_registration_success_response(client_id, SERVER_VERSION)
            self._send_response(conn, response)
            print(f"[INFO] Registered client '{user_name}' ({client_id.hex()})")
        except Exception as exc:
            print(f"[ERROR] Registration failed: {exc}")
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))

    def _handle_users_list(self, conn: socket.socket, requester_id: bytes, payload: bytes) -> None:
        if len(payload) != 0 or not self.db.client_exists(requester_id):
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return
        self.db.update_last_seen(requester_id)
        users = self.db.get_other_clients(requester_id)
        self._send_response(conn, encode_users_list_response(users, SERVER_VERSION))

    def _handle_get_public_key(self, conn: socket.socket, requester_id: bytes, payload: bytes) -> None:
        if len(payload) != ID_SIZE or not self.db.client_exists(requester_id):
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return
        self.db.update_last_seen(requester_id)
        target_id = payload
        pub_key = self.db.get_public_key(target_id)
        if pub_key is None:
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return
        self._send_response(conn, encode_public_key_response(target_id, pub_key, SERVER_VERSION))

    def _handle_send_message(self, conn: socket.socket, requester_id: bytes, payload: bytes) -> None:
        min_size = ID_SIZE + 1 + 4
        if len(payload) < min_size or not self.db.client_exists(requester_id):
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return

        self.db.update_last_seen(requester_id)
        target_id = payload[:ID_SIZE]
        msg_type = payload[ID_SIZE]
        content_size = struct.unpack("<I", payload[ID_SIZE + 1 : min_size])[0]
        content = payload[min_size:]

        if len(content) != content_size:
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return

        valid_types = {t.value for t in MessageTypes}
        if msg_type not in valid_types:
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return

        if msg_type == MessageTypes.SymmetricKeyRequest.value and content_size != 0:
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return

        try:
            msg_id = self.db.store_message(requester_id, target_id, msg_type, content)
            self._send_response(conn, encode_message_sent_response(target_id, msg_id, SERVER_VERSION))
        except Exception as exc:
            print(f"[ERROR] Failed storing message: {exc}")
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))

    def _handle_get_pending_messages(self, conn: socket.socket, requester_id: bytes, payload: bytes) -> None:
        if len(payload) != 0 or not self.db.client_exists(requester_id):
            self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            return
        self.db.update_last_seen(requester_id)
        pending = self.db.pop_pending_messages(requester_id)
        self._send_response(conn, encode_pending_messages_response(pending, SERVER_VERSION))

    def _client_worker(self, conn: socket.socket, addr) -> None:
        print(f"[INFO] Client connected from {addr}")
        try:
            while not self._stop_event.is_set():
                header, payload = decode_request(conn)
                if header is None:
                    break

                if header.code == ClientRequestCodes.Register.value:
                    self._handle_register(conn, payload)
                elif header.code == ClientRequestCodes.UsersList.value:
                    self._handle_users_list(conn, header.client_id, payload)
                elif header.code == ClientRequestCodes.GetUserPublicKey.value:
                    self._handle_get_public_key(conn, header.client_id, payload)
                elif header.code == ClientRequestCodes.SendMessage.value:
                    self._handle_send_message(conn, header.client_id, payload)
                elif header.code == ClientRequestCodes.GetPendingMessages.value:
                    self._handle_get_pending_messages(conn, header.client_id, payload)
                else:
                    self._send_response(conn, encode_general_error_response(SERVER_VERSION))
        except ConnectionError:
            pass
        except Exception as exc:
            print(f"[ERROR] Error handling client {addr}: {exc}")
            try:
                self._send_response(conn, encode_general_error_response(SERVER_VERSION))
            except Exception:
                pass
        finally:
            try:
                conn.close()
            except Exception:
                pass
            print(f"[INFO] Connection closed with {addr}")

    def serve_forever(self) -> None:
        print(f"[INFO] Server listening on {self.host}:{self.port} (version {SERVER_VERSION})")
        try:
            while not self._stop_event.is_set():
                try:
                    conn, addr = self.server_socket.accept()
                except socket.timeout:
                    continue
                t = threading.Thread(target=self._client_worker, args=(conn, addr), daemon=True)
                self._client_threads.append(t)
                t.start()
        finally:
            self.shutdown()

    def shutdown(self) -> None:
        if self._stop_event.is_set():
            return
        print("[INFO] Shutting down server...")
        self._stop_event.set()
        try:
            self.server_socket.close()
        except Exception:
            pass
        for t in self._client_threads:
            if t.is_alive():
                t.join(timeout=2.0)


def main() -> None:
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    port = get_port_from_file()
    server = MessageUServer("0.0.0.0", port)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.shutdown()


if __name__ == "__main__":
    main()
