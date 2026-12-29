import sqlite3

DB_FILE = "readings.db"

CREATE_TABLE = """
CREATE TABLE IF NOT EXISTS readings (
    device TEXT NOT NULL,
    boot INTEGER NOT NULL,
    seq INTEGER NOT NULL,
    temperature_c REAL NOT NULL,
    ts INTEGER NOT NULL,
    PRIMARY KEY (device, boot, seq)
)
"""

def connect():
    conn = sqlite3.connect(DB_FILE)
    conn.execute(CREATE_TABLE)
    return conn

INSERT_READING = """
INSERT OR IGNORE INTO readings (device, boot, seq, temperature_c, ts)
VALUES (?, ?, ?, ?, ?)
"""

def save_reading(conn, device, data):
    values = (device, data['boot'], data['seq'], data['temperature_c'], data['ts'])
    cursor = conn.execute(INSERT_READING, values)
    conn.commit()
    return cursor.rowcount == 1


SELECT_LATEST = """
SELECT device, boot, seq, temperature_c, ts
FROM readings
ORDER BY boot DESC, seq DESC
LIMIT ?
"""

def get_latest(conn, limit):
    conn.row_factory = sqlite3.Row
    rows = conn.execute(SELECT_LATEST, (limit,)).fetchall()
    return [dict(row) for row in rows]