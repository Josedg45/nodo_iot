import pytest
import database

READING = {"boot": 1, "seq": 0, "temperature_c": 24.6, "ts": 1798508700}

@pytest.fixture
def conn():
    connection = database.connect(":memory:")
    yield connection
    connection.close()

def test_new_reading_is_saved(conn):
    assert database.save_reading(conn, "esp32-01", READING) is True     

def test_duplicate_is_ignored(conn):
    database.save_reading(conn, "esp32-01", READING)
    assert database.save_reading(conn, "esp32-01", READING) is False      
    assert len(database.get_latest(conn, 10)) == 1                    

def test_same_seq_after_reboot_is_saved(conn):
    database.save_reading(conn, "esp32-01", READING)
    after_reboot = {**READING, "boot": 2}
    assert database.save_reading(conn, "esp32-01", after_reboot) is True  