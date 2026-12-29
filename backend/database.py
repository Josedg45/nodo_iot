import sqlite3

DB_FILE = "readings.db"

CREATE_TABLE = """
CREATE TABLE IF NOT EXISTS readings (
    device TEXT NOT NULL,
    boot INTEGER NOT NULL,
    seq INTEGER NOT NULL,
    temperature_c REAL NOT NULL,
    ts INTEGER NOT NULL,
    sent INTEGER NOT NULL DEFAULT 0,
    PRIMARY KEY (device, boot, seq)
)
"""

def connect(path=DB_FILE):
    conn = sqlite3.connect(path)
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


SELECT_PENDING = """
SELECT device, boot, seq, temperature_c, ts
FROM readings
WHERE sent = 0
ORDER BY device, boot, seq
LIMIT ?
"""

MARK_SENT = "UPDATE readings SET sent = 1 WHERE device = ? AND boot = ? AND seq = ?"

def get_pending(conn, limit):
    conn.row_factory = sqlite3.Row
    rows = conn.execute(SELECT_PENDING, (limit,)).fetchall()
    return [dict(row) for row in rows]

def mark_sent(conn, reading):
    conn.execute(MARK_SENT, (reading["device"], reading["boot"], reading["seq"]))
    conn.commit()


