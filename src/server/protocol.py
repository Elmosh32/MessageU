from enum import Enum
import struct

ID_SIZE = 16
NAME_SIZE = 255
PUBLIC_KEY_SIZE = 160
REQUEST_HEADER_FORMAT = f"<{ID_SIZE}sBHI"
REQUEST_HEADER_SIZE = struct.calcsize(REQUEST_HEADER_FORMAT)  # 23 bytes
RESPONSE_HEADER_FORMAT = "<BHI"
RESPONSE_HEADER_SIZE = struct.calcsize(RESPONSE_HEADER_FORMAT)  # 7 bytes


class ClientRequestCodes(Enum):
    Register = 600
    UsersList = 601
    GetUserPublicKey = 602
    SendMessage = 603
    GetPendingMessages = 604


class MessageTypes(Enum):
    SymmetricKeyRequest = 1
    SymmetricKeySend = 2
    TextMessage = 3
    FileMessage = 4


class ServerResponseCodes(Enum):
    RegistrationSuccess = 2100
    UsersList = 2101
    PublicKey = 2102
    MessageSent = 2103
    PendingMessages = 2104
    GeneralError = 9000


class RequestHeader:
    def __init__(self, client_id: bytes, version: int, code: int, payload_size: int):
        self.client_id = client_id
        self.version = version
        self.code = code
        self.payload_size = payload_size

    def pack(self) -> bytes:
        return struct.pack(
            REQUEST_HEADER_FORMAT,
            self.client_id,
            self.version,
            self.code,
            self.payload_size,
        )

    @classmethod
    def unpack(cls, data: bytes) -> "RequestHeader":
        client_id, version, code, payload_size = struct.unpack(REQUEST_HEADER_FORMAT, data)
        return cls(client_id, version, code, payload_size)


class ResponseHeader:
    def __init__(self, version: int, code: int, payload_size: int):
        self.version = version
        self.code = code
        self.payload_size = payload_size

    def pack(self) -> bytes:
        return struct.pack(RESPONSE_HEADER_FORMAT, self.version, self.code, self.payload_size)


def recv_exact(sock, size: int) -> bytes:
    if size == 0:
        return b""
    chunks = []
    received = 0
    while received < size:
        chunk = sock.recv(size - received)
        if not chunk:
            if received == 0:
                return b""
            raise ConnectionError("Connection closed before receiving full data")
        chunks.append(chunk)
        received += len(chunk)
    return b"".join(chunks)


def decode_request(client_socket):
    header_data = recv_exact(client_socket, REQUEST_HEADER_SIZE)
    if header_data == b"":
        return None, b""
    if len(header_data) != REQUEST_HEADER_SIZE:
        raise ValueError("Failed to receive full request header")

    header = RequestHeader.unpack(header_data)
    payload_bytes = recv_exact(client_socket, header.payload_size)
    if len(payload_bytes) != header.payload_size:
        raise ValueError("Failed to receive full request payload")

    return header, payload_bytes


def pack_fixed_ascii_name(name: str) -> bytes:
    raw = name.encode("ascii")
    if len(raw) >= NAME_SIZE:
        raise ValueError("Name exceeds maximum allowed length")
    return raw.ljust(NAME_SIZE, b"\x00")


def unpack_fixed_ascii_name(raw_name: bytes) -> str:
    null_idx = raw_name.find(b"\x00")
    trimmed = raw_name if null_idx == -1 else raw_name[:null_idx]
    return trimmed.decode("ascii")


def encode_registration_success_response(client_id: bytes, version: int = 1) -> bytes:
    if len(client_id) != ID_SIZE:
        raise ValueError("Invalid client_id length")
    header = ResponseHeader(version, ServerResponseCodes.RegistrationSuccess.value, ID_SIZE)
    return header.pack() + client_id


def encode_users_list_response(users: list[tuple[bytes, str]], version: int = 1) -> bytes:
    entry_size = ID_SIZE + NAME_SIZE
    payload = bytearray()
    for uid, uname in users:
        if len(uid) != ID_SIZE:
            raise ValueError("Invalid user ID length")
        payload.extend(uid)
        payload.extend(pack_fixed_ascii_name(uname))
    header = ResponseHeader(version, ServerResponseCodes.UsersList.value, len(payload))
    return header.pack() + bytes(payload)


def encode_public_key_response(client_id: bytes, public_key: bytes, version: int = 1) -> bytes:
    if len(client_id) != ID_SIZE or len(public_key) != PUBLIC_KEY_SIZE:
        raise ValueError("Invalid client ID or public key size")
    payload = client_id + public_key
    header = ResponseHeader(version, ServerResponseCodes.PublicKey.value, len(payload))
    return header.pack() + payload


def encode_message_sent_response(to_client_id: bytes, message_id: int, version: int = 1) -> bytes:
    if len(to_client_id) != ID_SIZE:
        raise ValueError("Invalid target client ID length")
    payload = to_client_id + struct.pack("<I", message_id)
    header = ResponseHeader(version, ServerResponseCodes.MessageSent.value, len(payload))
    return header.pack() + payload


def encode_pending_messages_response(messages: list[tuple[bytes, int, int, bytes]], version: int = 1) -> bytes:
    # Each tuple: (from_client_id, message_id, message_type, content_bytes)
    payload = bytearray()
    for from_id, msg_id, msg_type, content in messages:
        if len(from_id) != ID_SIZE:
            raise ValueError("Invalid sender client ID length")
        payload.extend(from_id)
        payload.extend(struct.pack("<IBI", msg_id, msg_type, len(content)))
        payload.extend(content)
    header = ResponseHeader(version, ServerResponseCodes.PendingMessages.value, len(payload))
    return header.pack() + bytes(payload)


def encode_general_error_response(version: int = 1) -> bytes:
    header = ResponseHeader(version, ServerResponseCodes.GeneralError.value, 0)
    return header.pack()
