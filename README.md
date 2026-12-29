# nodo_iot

An end-to-end IoT pipeline built to survive bad networks. An ESP32 measures every 5 seconds and publishes over MQTT, and a Python backend validates, stores, serves and forwards the readings without duplicates.

The temperature is simulated for now: the focus of the project is moving the data reliably, not the sensor.

## Architecture

```mermaid
flowchart LR
    subgraph ESP32["ESP32: ESP-IDF + FreeRTOS"]
        S["sensor_task<br/>every 5 s"] --> Q[["Queue<br/>20 readings"]]
        Q --> O["output_task"]
        O --> C["MQTT client<br/>keeps unsent messages 15 min"]
    end

    C -- "QoS 1" --> B(["Mosquitto<br/>broker"])
    B -- "QoS 1" --> R["receiver.py<br/>validates"]

    subgraph Backend["Backend: Python"]
        R --> D[("SQLite<br/>no duplicates")]
        D --> A["api.py<br/>FastAPI"]
        D --> F["forwarder.py<br/>timeout + backoff"]
    end

    A -- "GET /readings" --> W["Dashboard"]
    F -- "POST" --> N(["Cloud<br/>fake_cloud.py for testing"])
```

## Message format

Topic: `home/<device>/readings`

```json
{"boot": 63, "seq": 59, "temperature_c": 24.6, "ts": 1798510988}
```

| Field | Meaning |
|---|---|
| `boot` | How many times the device has started. Stored in flash, so it survives power loss |
| `seq` | Reading number since the last start |
| `temperature_c` | Temperature in Celsius |
| `ts` | UTC time of the **measurement**, in Unix seconds |

`device` + `boot` + `seq` identify a reading. `home/<device>/status` holds `online` or `offline`, using a retained message and an MQTT Last Will.

## Design decisions

| Problem | Solution |
|---|---|
| A slow network must not delay measurements | Separate FreeRTOS tasks connected by a queue. The sensor never waits |
| Wi-Fi or the broker goes down | Automatic reconnection. The MQTT client keeps unsent messages for 15 minutes (the default is 30 seconds) |
| QoS 1 can deliver a message twice | Primary key on `device, boot, seq` with `INSERT OR IGNORE` |
| `seq` restarts at 0 after a reboot | Persistent boot counter in NVS |
| Readings can arrive late or out of order | The timestamp is taken when measuring, and queries sort by `boot` and `seq` |
| The backend is closed for a while | Persistent MQTT session: the broker holds its messages |
| A corrupt message arrives | It is logged and ignored. The receiver keeps running |
| The cloud is down or saturated | 5 s timeout and exponential backoff from 1 to 60 s. A reading is marked as sent only after it is accepted |

### Seen on the real device

A duplicate caused by QoS 1:

```text
{"seq": 6, "temperature_c": 27.7, "ts": 30}
{"seq": 6, "temperature_c": 27.7, "ts": 30}
```

Readings arriving out of order after a reconnection:

```text
{"boot": 51, "seq": 3, "temperature_c": 29.3, "ts": 1798505717}
{"boot": 51, "seq": 0, "temperature_c": 29.8, "ts": 0}
{"boot": 51, "seq": 1, "temperature_c": 24.9, "ts": 5}
{"boot": 51, "seq": 2, "temperature_c": 25.1, "ts": 1798505712}
```

## Project structure

```text
main/                 ESP32 firmware
  nodo_iot.c          startup and output task
  node_sensor.c       measurement task
  node_wifi.c         connection and reconnection
  node_mqtt.c         broker, status and publishing
  node_time.c         UTC time over SNTP
  node_storage.c      boot counter in flash
  Kconfig.projbuild   Wi-Fi and broker settings
backend/              Python services
  receiver.py         MQTT to SQLite
  database.py         storage and queries
  api.py              REST API and dashboard
  forwarder.py        sends readings to the cloud
  fake_cloud.py       server that fails on purpose, for testing
  test_*.py           automated tests
mosquitto.conf        broker settings for local development
```

## How to run it

You need an ESP32, [ESP-IDF 5.5](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/get-started/index.html), Python 3.10 or newer, and [Mosquitto](https://mosquitto.org/download/). The commands below are for Windows PowerShell.

**1. Broker**

```powershell
& "C:\Program Files\mosquitto\mosquitto.exe" -c mosquitto.conf -v
```

**2. Firmware**, from an ESP-IDF terminal. The ESP32 only supports 2.4 GHz Wi-Fi.

```powershell
idf.py set-target esp32
idf.py menuconfig          # Node settings: Wi-Fi and the IP of the broker
idf.py -p COM4 flash monitor
```

**3. Backend**

```powershell
cd backend
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

Run each service in its own terminal, from `backend` and with the environment active:

```powershell
python receiver.py
fastapi dev api.py
```

Open http://127.0.0.1:8000 for the dashboard, or http://127.0.0.1:8000/docs for the API documentation.

To try the forwarder against a server that fails on purpose:

```powershell
fastapi dev fake_cloud.py --port 9000
python forwarder.py
```

## API

| Request | Returns |
|---|---|
| `GET /` | Live dashboard |
| `GET /readings?limit=20` | Latest readings, newest first. `limit` goes from 1 to 500 |

## Tests

```powershell
cd backend
python -m pytest -v
```

They cover duplicates, readings after a reboot, corrupt messages, invalid API requests, and retries. No board, broker or internet connection is needed.

## Limitations and next steps

- Unsent readings are kept in RAM, so they are lost if the board loses power while offline.
- The broker has no password or encryption. It is meant for a trusted local network only.
- Readings taken before the clock syncs have a small `ts` (seconds since startup). They keep their order, and their time could be calculated afterwards.
- Pending: a full test with 10 minutes offline, a real temperature sensor, and a real cloud such as Azure IoT Hub.
