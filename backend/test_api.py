import pytest
from fastapi.testclient import TestClient
import api
import database


@pytest.fixture
def client(tmp_path, monkeypatch):
    path = tmp_path / "test.db"
    original_connect = database.connect
    monkeypatch.setattr(database, "connect", lambda: original_connect(path))

    conn = database.connect()
    for seq in range(3):
        reading = {"boot": 1, "seq": seq, "temperature_c": 24.6, "ts": 0}
        database.save_reading(conn, "esp32-01", reading)
    conn.close()

    return TestClient(api.app)


def test_readings_returns_newest_first(client):
    response = client.get("/readings?limit=2")
    assert response.status_code == 200
    assert [reading["seq"] for reading in response.json()] == [2, 1]


@pytest.mark.parametrize("limit", [-1, 0, 501])
def test_invalid_limit_is_rejected(client, limit):
    assert client.get(f"/readings?limit={limit}").status_code == 422
