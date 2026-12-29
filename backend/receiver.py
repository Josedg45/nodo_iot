import paho.mqtt.client as mqtt
import json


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
    print(f"Device ID: {device_id}, Boot Count: {data['boot']}, Sequence: {data['seq']}, Temperature: {data['temperature_c']}")

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_connect = on_connect
client.on_message = on_message

client.connect(BROKER, 1883)
client.loop_forever()