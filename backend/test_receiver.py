from types import SimpleNamespace
import pytest
import database
import receiver


def make_message(payload):
    return SimpleNamespace(topic="home/esp32-01/readings", payload=payload)


def test_valid_message_is_saved(conn):
    payload = b'{"boot": 1, "seq": 0, "temperature_c": 24.6, "ts": 0}'
    receiver.on_message(None, conn, make_message(payload))

    readings = database.get_latest(conn, 10)
    assert len(readings) == 1
    assert readings[0]["device"] == "esp32-01"


@pytest.mark.parametrize("payload", [b"hola", b"\xff", b'{"seq": 4}', b"5"])
def test_invalid_message_is_ignored(conn, payload):
    receiver.on_message(None, conn, make_message(payload))
    assert database.get_latest(conn, 10) == []
