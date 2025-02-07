from enum import Enum
from datetime import datetime
import uuid


class RegisteredClient:
    clients = {}


class clientFieldSize(Enum):
    ID = 16
    USER_NAME = 255
    PUBLIC_KEY = 160


class Client:
    def __init__(self, user_name, public_key, last_seen):
        self.id = self.create_unique_id()
        self.user_name = user_name
        self.public_key = public_key
        self.last_seen = last_seen

    def create_unique_id(self):
        return uuid.uuid4().bytes

    def __str__(self):
        return f"ID: {self.id}, User Name: {self.user_name}, Public Key: {self.public_key}, Last Seen: {self.last_seen}"
