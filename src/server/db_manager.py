import sqlite3
from registered_users import *
from pending_messages import PendingMessage

DB_FILE = "defensive.db"
USER_TABLE = "registered_users"
PENDING_MESSAGES_TABLE = "pending_messages"


class DbManager:
    def __init__(self):
        self.create_table()

    #    def create_table(self, data):
    #         print(f"cREATE TABLE {data.__class__.__name__}")
    #         conn = sqlite3.connect("defensive.db")
    #         c = conn.cursor()

    #         if data.__class__.__name__ == "User":
    #             c.execute(
    #                 """CREATE TABLE IF NOT EXISTS registered_users (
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
    #                 user_id TEXT NOT NULL,
    #                 message TEXT NOT NULL,
    #                 timestamp timestamp
    #             )"""
    #             )

    #         conn.commit()
    #         conn.close()

    def create_table(self):
        conn = sqlite3.connect(DB_FILE)
        c = conn.cursor()
        self.create_user_table(c)
        self.create_pending_messages_table(c)

        conn.commit()
        conn.close()

    def create_user_table(self, c):
        c.execute(
            f"""CREATE TABLE IF NOT EXISTS {USER_TABLE} (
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
            user_id TEXT NOT NULL,
            message TEXT NOT NULL,
            timestamp timestamp
        )"""
        )

    def insert_data(self, data):
        try:
            if data.__class__.__name__ == "User":
                self.insert_user(data)
            elif data.__class__.__name__ == "PendingMessage":
                self.insert_pending_message(data)
            else:
                return False
        except Exception as e:
            print(e)
            return False

        return True

    def insert_user(self, user):
        try:
            self.check_user_fields(user)

            conn = sqlite3.connect("defensive.db")
            c = conn.cursor()
            c.execute(
                "INSERT INTO registered_users VALUES (?, ?, ?, ?)",
                (user.id, user.user_name, user.public_key, user.last_seen),
            )
            conn.commit()
            conn.close()
        except Exception as e:
            raise ValueError(f'[ERROR] - Cant add "{user.user_name}" to db - {e}')

    def insert_pending_message(self, message):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "INSERT INTO pending_messages VALUES (?, ?, ?, ?)",
            (message.id, message.user_id, message.message, message.timestamp),
        )
        conn.commit()
        conn.close()

    def check_user_fields(self, user):
        if len(user.id) != UserFieldSize.ID.value:
            raise ValueError(
                f'[ERROR] - Cant add "{user.user_name}" to db - Invalid ID'
            )
        elif (
            len(user.user_name) > UserFieldSize.USER_NAME.value
            or len(user.user_name) == 0
        ):
            raise ValueError("Invalid user name")
        elif (
            len(user.public_key) > UserFieldSize.PUBLIC_KEY.value
            or len(user.public_key) == 0
        ):
            print("public_key-size", user.public_key.__sizeof__())
            print("public_key", user.public_key)
            raise ValueError("Invalid public key")
        elif self.user_id_exists(user.id):
            raise ValueError(f"user with id {user.id} already exists")
        elif self.user_name_exists(user.user_name):
            raise ValueError(f"user with same name already exists")

    def user_id_exists(self, id):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT * FROM registered_users WHERE id=?", (id,))
        if c.fetchone():
            conn.close()
            return True
        conn.close()
        return False

    def user_name_exists(self, user_name):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT * FROM registered_users WHERE user_name=?", (user_name,))
        if c.fetchone():
            conn.close()
            return True
        conn.close()
        return False

    def get_user_name(self, user):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute("SELECT user_name FROM registered_users WHERE id=?", (user.id,))
        user_name = c.fetchone()[0]
        conn.close()
        return user_name

    def get_user_id(self, user):
        id = None
        try:
            conn = sqlite3.connect("defensive.db")
            c = conn.cursor()
            c.execute(
                "SELECT id FROM registered_users WHERE user_name=?",
                (user.user_name,),
            )
            id = c.fetchone()[0]
            conn.close()
            return id
        except Exception as e:
            return id

    def get_user_public_key(self, user):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT public_key FROM registered_users WHERE user_name=?",
            (user.user_name,),
        )
        public_key = c.fetchone()[0]
        conn.close()
        return public_key

    def get_user_last_seen(self, user):
        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT Last_seen FROM registered_users WHERE user_name=?",
            (user.user_name,),
        )
        last_seen = c.fetchone()[0]
        conn.close()
        return last_seen

    def user_exists(self, user):
        if (
            self.get_user_id(user) == user.id
            and self.get_user_name(user) == user.user_name
        ):
            return True
        return False

    def get_users(self, user):
        # get id and username from all users except the one with the given name
        if not self.user_exists(user):
            raise ValueError(
                f"[ERROR] - In get user list - got invalid details for {user.user_name}"
            )

        conn = sqlite3.connect("defensive.db")
        c = conn.cursor()
        c.execute(
            "SELECT id, user_name FROM registered_users WHERE user_name!=?",
            (user.user_name,),
        )
        users = c.fetchall()
        conn.close()
        return users
