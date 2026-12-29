import time
import requests
import database

CLOUD_URL = "http://127.0.0.1:9000/ingest"

def send(reading):
    wait = 1
    while True:
        try:
            response = requests.post(CLOUD_URL, json=reading, timeout=5)
            if response.ok:
                print("Sent:", reading["seq"])
                return
            reason = f"HTTP {response.status_code}"
        except requests.RequestException as error:
            reason = type(error).__name__

        print(f"Failed ({reason}), retrying in {wait} s")
        time.sleep(wait)
        wait = min(wait * 2, 60)


def main():
    conn = database.connect()

    while True:
        pending = database.get_pending(conn, 50)
        for reading in pending:
            send(reading)
            database.mark_sent(conn, reading)
        if not pending:
            time.sleep(5)


if __name__ == "__main__":
    main()
