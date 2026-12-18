import sqlite3
import uuid
from datetime import datetime
from protocol import ID_SIZE, NAME_SIZE, PUBLIC_KEY_SIZE

DB_FILE = "defensive.db"
SERVER_VERSION = 2


class DbManager:
    def __init__(self, db_path: str = DB_FILE):
        self.db_path = db_path
        self._init_db()

    def _connect(self) -> sqlite3.Connection:
        conn = sqlite3.connect(self.db_path, check_same_thread=False)
        conn.row_factory = sqlite3.Row
        return conn

    def _init_db(self) -> None:
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                """
                CREATE TABLE IF NOT EXISTS clients (
                    ID BLOB NOT NULL PRIMARY KEY,
                    UserName TEXT UNIQUE NOT NULL,
                    PublicKey BLOB NOT NULL,
                    LastSeen TEXT NOT NULL
                )
                """
            )
            cursor.execute(
                """
                CREATE TABLE IF NOT EXISTS messages (
                    ID INTEGER PRIMARY KEY AUTOINCREMENT,
                    ToClient BLOB NOT NULL,
                    FromClient BLOB NOT NULL,
                    Type INTEGER NOT NULL,
                    Content BLOB NOT NULL
                )
                """
            )
            conn.commit()

    def register_client(self, user_name: str, public_key: bytes) -> bytes:
        if not user_name or len(user_name.encode("ascii")) >= NAME_SIZE:
            raise ValueError("Invalid username")
        if len(public_key) != PUBLIC_KEY_SIZE:
            raise ValueError("Invalid public key size")

        now_str = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute("SELECT 1 FROM clients WHERE UserName = ?", (user_name,))
            if cursor.fetchone() is not None:
                raise ValueError("Username already exists")

            while True:
                client_id = uuid.uuid4().bytes
                cursor.execute("SELECT 1 FROM clients WHERE ID = ?", (client_id,))
                if cursor.fetchone() is None:
                    break

            cursor.execute(
                "INSERT INTO clients (ID, UserName, PublicKey, LastSeen) VALUES (?, ?, ?, ?)",
                (sqlite3.Binary(client_id), user_name, sqlite3.Binary(public_key), now_str),
            )
            conn.commit()
            return client_id

    def client_exists(self, client_id: bytes) -> bool:
        if len(client_id) != ID_SIZE:
            return False
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute("SELECT 1 FROM clients WHERE ID = ?", (sqlite3.Binary(client_id),))
            return cursor.fetchone() is not None

    def update_last_seen(self, client_id: bytes) -> None:
        now_str = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                "UPDATE clients SET LastSeen = ? WHERE ID = ?",
                (now_str, sqlite3.Binary(client_id)),
            )
            conn.commit()

    def get_other_clients(self, requester_id: bytes) -> list[tuple[bytes, str]]:
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                "SELECT ID, UserName FROM clients WHERE ID != ? ORDER BY UserName ASC",
                (sqlite3.Binary(requester_id),),
            )
            return [(bytes(row["ID"]), str(row["UserName"])) for row in cursor.fetchall()]

    def get_public_key(self, target_client_id: bytes) -> bytes | None:
        if len(target_client_id) != ID_SIZE:
            return None
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                "SELECT PublicKey FROM clients WHERE ID = ?",
                (sqlite3.Binary(target_client_id),),
            )
            row = cursor.fetchone()
            return bytes(row["PublicKey"]) if row is not None else None

    def store_message(
        self,
        from_client_id: bytes,
        to_client_id: bytes,
        msg_type: int,
        content: bytes,
    ) -> int:
        if not self.client_exists(to_client_id):
            raise ValueError("Target client does not exist")
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                "INSERT INTO messages (ToClient, FromClient, Type, Content) VALUES (?, ?, ?, ?)",
                (
                    sqlite3.Binary(to_client_id),
                    sqlite3.Binary(from_client_id),
                    int(msg_type),
                    sqlite3.Binary(content),
                ),
            )
            conn.commit()
            return int(cursor.lastrowid) & 0xFFFFFFFF

    def pop_pending_messages(self, client_id: bytes) -> list[tuple[bytes, int, int, bytes]]:
        with self._connect() as conn:
            cursor = conn.cursor()
            cursor.execute(
                """
                SELECT ID, FromClient, Type, Content
                FROM messages
                WHERE ToClient = ?
                ORDER BY ID ASC
                """,
                (sqlite3.Binary(client_id),),
            )
            rows = cursor.fetchall()
            result: list[tuple[bytes, int, int, bytes]] = []
            msg_ids: list[int] = []
            for row in rows:
                msg_id = int(row["ID"])
                msg_ids.append(msg_id)
                result.append(
                    (
                        bytes(row["FromClient"]),
                        msg_id & 0xFFFFFFFF,
                        int(row["Type"]),
                        bytes(row["Content"]),
                    )
                )

            if msg_ids:
                placeholders = ",".join("?" for _ in msg_ids)
                cursor.execute(f"DELETE FROM messages WHERE ID IN ({placeholders})", msg_ids)
                conn.commit()

            return result
