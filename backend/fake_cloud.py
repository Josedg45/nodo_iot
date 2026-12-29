import random
import time
from fastapi import FastAPI, HTTPException

app = FastAPI(title="Fake cloud")

@app.post("/ingest")
def ingest(reading: dict):
    chance = random.random()
    if chance < 0.3:
        raise HTTPException(status_code=503)   # server down
    if chance < 0.5:
        raise HTTPException(status_code=429)   # too many requests
    if chance < 0.6:
        time.sleep(10)                         # too slow
    print("Accepted:", reading)
    return {"status": "ok"}