from fastapi import FastAPI, Query
from fastapi.responses import FileResponse
import database

app = FastAPI(title="nodo_iot API")

@app.get("/readings")
def read_readings(limit: int = Query(20, ge=1, le=500)):
    conn = database.connect()
    try:
        return database.get_latest(conn, limit)
    finally:
        conn.close()


@app.get("/")
def read_dashboard():
    return FileResponse("index.html")
