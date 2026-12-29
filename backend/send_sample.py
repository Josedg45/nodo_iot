import json
import paho.mqtt.publish as publish

reading = {"boot": 1, "seq": 9, "temperature_c": 20.0, "ts": 0}

for _ in range(2):
    publish.single("home/test/readings", json.dumps(reading), qos=1, hostname="localhost")