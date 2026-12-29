import pytest
import database


@pytest.fixture
def conn():
    connection = database.connect(":memory:")
    yield connection
    connection.close()
