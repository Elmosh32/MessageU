from db_manager import *


def test_db_manager():
    c1 = Client(
        "John Do",
        "public_key",
        datetime.now().strftime("%H:%M"),
    )

    c2 = Client("sad boy", "public_key", datetime.now().strftime("%H:%M"))
    c3 = Client("lian shvarz", "public_key", datetime.now().strftime("%H:%M"))
    c4 = Client(
        "liav aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "public_key",
        datetime.now().strftime("%H:%M"),
    )

    c5 = Client("sad boy", "public_key", datetime.now().strftime("%H:%M"))

    DbManager().insert_data(c4)
    DbManager().insert_data(c1)
    DbManager().insert_data(c2)
    DbManager().insert_data(c2)
    DbManager().insert_data(c3)
    DbManager().insert_data(
        Client(
            "liav aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
            "public_key",
            datetime.now().strftime("%H:%M"),
        )
    )
    DbManager().insert_data(c3)
    DbManager().insert_data(
        Client(
            "",
            "public_key",
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            None,
            "public_key",
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            None,
            "",
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            None,
            None,
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            "",
            "",
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            "yosef",
            "",
            datetime.now().strftime("%H:%M"),
        )
    )

    DbManager().insert_data(
        Client(
            "por",
            None,
            datetime.now().strftime("%H:%M"),
        )
    )

    try:
        print(DbManager().get_clients(c1))
        c8 = Client(
            "por",
            "None",
            datetime.now().strftime("%H:%M"),
        )
        print(DbManager().get_clients(c8))
    except Exception as e:
        print(e)
