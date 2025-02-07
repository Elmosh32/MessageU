from enum import Enum


class client(Enum):
    FILE_RESTORED = 210  # the file was found and successfully restored
    FILE_LIST_SENT = 211  # the list of all files was sent to the client
    FILE_OPERATION_SUCCESS = 212  # nackup or delete operation was successful
    FILE_NOT_FOUND = 1001  # The requested file does not exist
    CLIENT_HAS_NO_FILES = 1002  # no files exist on the server for this client
    SERVER_ERROR = 1003  # a general error occurred. Server issue


class PendingMessage:
    def __init__(self, client_id, message, timestamp):
        self.id = self.create_unique_id()
        self.client_id = client_id
        self.message = message
        self.timestamp = timestamp

    def __str__(self):
        return f"ID: {self.id}, Client ID: {self.client_id}, Message: {self.message}, Timestamp: {self.timestamp}"
