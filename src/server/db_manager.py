import sqlite3
from registered_clients import *
from pending_messages import PendingMessage

DB_FILE = "defensive.db"
CLIENT_TABLE = "registered_clients"
PENDING_MESSAGES_TABLE = "pending_messages"


class DbManager:
    def __init__(self):
        self.create_table()

    #    def create_table(self, data):
    #         print(f"cREATE TABLE {data.__class__.__name__}")
    #         conn = sqlite3.connect("defensive.db")
    #         c = conn.cursor()

    #         if data.__class__.__name__ == "Client":
    #             c.execute(
    #                 """CREATE TABLE IF NOT EXISTS registered_clients (
    #                 id UUID PRIMARY KEY,
    #                 user_name TEXT NOT NULL,
    #                 public_key TEXT NOT NULL,
    #                 Last_seen timestamp
    #             )"""
    #             )
    #         elif data.__class__.__name__ == "PendingMessage":
    #             c.execute(
    #                 """CREATE TABLE IF NOT EXISTS pending_messages (
    #                 id UUID PRIMARY KEY,
    #                 client_id TEXT NOT NULL,
    #                 message TEXT NOT NULL,
    #                 timestamp timestamp
    #             )"""
    #             )

    #         conn.commit()
    #         conn.close()

    def create_table(self):
        conn = sqlite3.connect(DB_FILE)
        c = conn.cursor()
        self.create_client_table(c)
        self.create_pending_messages_table(c)

        conn.commit()
        conn.close()

    def create_client_table(self, c):
        c.execute(
            f"""CREATE TABLE IF NOT EXISTS {CLIENT_TABLE} (
            id BLOB NOT NULL PRIMARY KEY,
            user_name TEXT UNIQUE NOT NULL,
            public_key TEXT NOT NULL,
            Last_seen timestamp
        );
        """
        )

    def create_pending_messages_table(self, c):
        c.execute(
            f"""CREATE TABLE IF NOT EXISTS {PENDING_MESSAGES_TABLE} (
            id UUID PRIMARY KEY,
            client_id TEXT NOT NULL,
            message TEXT NOT NULL,
            timestamp timestamp
        )"""
        )

    def insert_data(self, data):
        try:
            if data.__class__.__name__ == "Client":
                self.insert_client(data)
            elif data.__class__.__name__ == "PendingMessage":
                self.insert_pending_message(data)
            else:
                return False
        except Exception as e:
            print(e)
            return False

        return True

    def insert_client(self, client):
        try:
            self.check_client_fields(client)

            conn = sqlite3.connect("defensive.db")
            c = conn.cursor()
            c.execute(
                "INSERT INTO registered_clients VALUES (?, ?, ?, ?)",
                (client.id, client.user_name, client.public_key, client.last_seen),
            )
            conn.commit()
            conn.close()
        except Exception as e:
            raise ValueError(f'[ERROR] - Cant add "{client.user_name}" to db - {e}')

    def insert_pending_message(self, message):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "INSERT INTO pending_messages VALUES (?, ?, ?, ?)",
            (message.id, message.client_id, message.message, message.timestamp),
        )
        conn.commit()
        conn.close()

    def check_client_fields(self, client):
        if len(client.id) != clientFieldSize.ID.value:
            raise ValueError(
                f'[ERROR] - Cant add "{client.user_name}" to db - Invalid ID'
            )
        elif (
            len(client.user_name) > clientFieldSize.USER_NAME.value
            or len(client.user_name) == 0
        ):
            raise ValueError("Invalid user name")
        elif (
            len(client.public_key) > clientFieldSize.PUBLIC_KEY.value
            or len(client.public_key) == 0
        ):
            raise ValueError("Invalid public key")
        elif self.client_id_exists(client.id):
            raise ValueError(f"client with id {client.id} already exists")
        elif self.client_name_exists(client.user_name):
            raise ValueError(f"client with same name already exists")

    def client_id_exists(self, id):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT * FROM registered_clients WHERE id=?", (id,))
        if c.fetchone():
            conn.close()
            return True
        conn.close()
        return False

    def client_name_exists(self, user_name):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT * FROM registered_clients WHERE user_name=?", (user_name,))
        if c.fetchone():
            conn.close()
            return True
        conn.close()
        return False

    def get_client_name(self, client):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT user_name FROM registered_clients WHERE id=?", (client.id,))
        user_name = c.fetchone()[0]
        conn.close()
        return user_name

    def get_client_id(self, client):
        id = None
        try:
            conn = sqlite3.connect("defensive.db")
            c = conn.cursor()
            c.execute(
                "SELECT id FROM registered_clients WHERE user_name=?",
                (client.user_name,),
            )
            id = c.fetchone()[0]
            conn.close()
            return id
        except Exception as e:
            return id

    def get_client_public_key(self, client):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT public_key FROM registered_clients WHERE user_name=?",
            (client.user_name,),
        )
        public_key = c.fetchone()[0]
        conn.close()
        return public_key

    def get_client_last_seen(self, client):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT Last_seen FROM registered_clients WHERE user_name=?",
            (client.user_name,),
        )
        last_seen = c.fetchone()[0]
        conn.close()
        return last_seen

    def client_exists(self, client):
        if (
            self.get_client_id(client) == client.id
            and self.get_client_name(client) == client.user_name
        ):
            return True
        return False

    def get_clients(self, client):
        # get id and username from all clients except the one with the given name
        if not self.client_exists(client):
            raise ValueError(
                f"[ERROR] - In get client list - got invalid details for {client.user_name}"
            )

        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT id, user_name FROM registered_clients WHERE user_name!=?",
            (client.user_name,),
        )
        clients = c.fetchall()
        conn.close()
        return clients
