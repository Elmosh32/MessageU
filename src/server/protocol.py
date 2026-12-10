# protocol.py

from enum import Enum
import json
import struct
import binascii

ID_SIZE = 16


################################## Request parsing ##################################
class ClientRequestCodes(Enum):
    Register = 600
    UsersList = 601
    GetUserPublicKey = 602
    SendMessage = 603
    GetPendingMessages = 604


class RequestFieldsPosition(Enum):
    ClientIdStart = 0
    ClientIdEnd = 16
    VersionStart = 16
    VersionEnd = 17
    CodeStart = 17
    CodeEnd = 19
    PayloadSizeStart = 19
    PayloadSizeEnd = 23


################################## Response builders ##################################


class ServerResponseCodes(Enum):
    RegistrationSuccess = 2100
    UsersList = 2101
    PublicKey = 2102
    MessageSent = 2103
    PendingMessages = 2104
    GeneralError = 9000


class RequestHeader:
    def __init__(self, client_id, version, code, payload_size):
        self.client_id = client_id
        self.version = version
        self.code = code
        self.payload_size = payload_size

    def encode(self):
        return struct.pack(
            f">{ID_SIZE}s B H I",
            self.client_id,
            self.version,
            self.code,
            self.payload_size,
        )


class ResponseHeader:
    def __init__(self, version, code, payload_size):
        self.version = version
        self.code = code
        self.payload_size = payload_size

    def encode(self):
        return struct.pack(f">B H I", self.version, self.code, self.payload_size)


################################## Protocol Helper Functions ##################################


def decode_request(client_socket):
    header_format = f">{ID_SIZE}s B H I"
    header_size = struct.calcsize(header_format)

    header_data = client_socket.recv(header_size)
    if len(header_data) != header_size:
        raise ValueError("Failed to receive full header")

    # client_id, version, code, payload_size = struct.unpack(header_format, header_data)
    (
        RequestHeader.client_id,
        RequestHeader.version,
        RequestHeader.code,
        RequestHeader.payload_size,
    ) = struct.unpack(header_format, header_data)

    payload_data = b""
    while len(payload_data) < RequestHeader.payload_size:
        chunk = client_socket.recv(RequestHeader.payload_size - len(payload_data))
        if not chunk:
            raise ValueError("Connection lost while receiving payload")
        payload_data += chunk

    payload = payload_data.decode("utf-8")

    return {
        RequestHeader: RequestHeader,
        payload: payload,
    }


def encode_response(code, user, version=1):
    print("Code:", code)
    if code == ServerResponseCodes.RegistrationSuccess.value:
        print("Registration success")
        return encode_registration_success_response(code, user, version)
    elif code == ServerResponseCodes.UsersList.value:
        return encode_users_list_response(user, version)
    else:
        print("General error")
        return encode_general_error_response(version, code)


def encode_registration_success_response(code, user, version):
    header = ResponseHeader(version, code, len(user.id))
    header_bytes = header.encode()

    print("Header bytes:", header_bytes)
    print("User ID:", user.id)
    print("User ID length:", len(user.id))
    print("code:", code)

    # ✅ הוספת ה-User ID לגוף התגובה
    response_bytes = header_bytes + user.id
    print("Response bytes:", response_bytes)
    print("Response bytes:", binascii.hexlify(response_bytes))  # ✅ הדפס תשובה שלמה

    return response_bytes  # ✅ עכשיו מחזירים גם את ה-User ID


def encode_users_list_response(user, version):
    pass


def encode_general_error_response(version, code):
    header = ResponseHeader(version, code, 0)
    return header.encode()
