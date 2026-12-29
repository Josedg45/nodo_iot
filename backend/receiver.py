import paho.mqtt.client as mqtt
import json
import database

BROKER = "localhost"
TOPIC = "home/+/readings"

def on_connect(client, userdata, flags, reason_code, properties):
    print("Connected:",reason_code)
    client.subscribe(TOPIC,qos=1)

def on_message(client, userdata, msg):
    try:
        text = msg.payload.decode("utf-8")
        data = json.loads(text)
        print(f"Received message on topic {msg.topic}: {data}")
    except ValueError:
        print(f"Failed to decode JSON: {msg.payload}")
        return
    device_id = msg.topic.split("/")[1]
    
    try:
        is_new = database.save_reading(conn, device_id, data)
    except KeyError as error:
        print(f"Missing field {error}: {data}")
        return

    if is_new:
        print(f"[{device_id}] Saved boot={data['boot']} seq={data['seq']}")
    else:
        print(f"[{device_id}] Duplicate ignored boot={data['boot']} seq={data['seq']}")


conn = database.connect()

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                    client_id="backend",
                    clean_session=False,)
client.on_connect = on_connect
client.on_message = on_message

client.connect(BROKER, 1883)
client.loop_forever()