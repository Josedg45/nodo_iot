from fastapi import FastAPI,Query
import database
from fastapi.responses import FileResponse

app = FastAPI(title="nodo_iot API")

@app.get("/readings")
def read_readings(limit: int = Query(20, ge=1, le=500)):
    conn = database.connect()
    try:
        return database.get_latest(conn, limit)
    finally:
        conn.close()


@app.get("/read_dashboard")
def read_dashboard(limit: int = Query(20, ge=1, le=500)):
    return FileResponse("index.html")