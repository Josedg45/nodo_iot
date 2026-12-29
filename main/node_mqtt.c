#include "node_mqtt.h"
#include "node_storage.h"
#include "esp_event.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include <stdio.h>

static const char *TAG = "node_mqtt";

static esp_mqtt_client_handle_t mqtt_client;

static void mqtt_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    switch (event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "MQTT connected");
            esp_mqtt_client_publish(mqtt_client, "home/esp32-01/status", "online", 0, 1, 1);
            break;
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "MQTT disconnected");
            break;
        case MQTT_EVENT_PUBLISHED:
            ESP_LOGI(TAG, "MQTT message published");
            break;
        case MQTT_EVENT_DELETED:
            ESP_LOGW(TAG, "Message expired before delivery");
            break;
        default:
            ESP_LOGI(TAG, "MQTT event id: %ld", event_id);
            break;
    }
}

void node_mqtt_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_NODE_MQTT_URI,
        .session.last_will.topic = "home/esp32-01/status",
        .session.last_will.msg = "offline",
        .session.last_will.qos = 1,
        .session.last_will.retain = 1,
        .session.keepalive = 15,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL));
    ESP_LOGI(TAG, "Starting MQTT client...");
    ESP_ERROR_CHECK(esp_mqtt_client_start(mqtt_client));
}

void node_mqtt_publish_reading(const reading_t *reading)
{
    char payload[128];
    snprintf(payload, sizeof(payload),
        "{\"boot\": %lu, \"seq\": %lu, \"temperature_c\": %.1f, \"ts\": %lld}",
        (unsigned long)node_storage_get_boot_count(), (unsigned long)reading->seq,
        reading->temperature, (long long)reading->timestamp);

    int msg_id = esp_mqtt_client_publish(mqtt_client, "home/esp32-01/readings", payload, 0, 1, 0);

    if (msg_id >= 0) {
        ESP_LOGI(TAG, "Queued for MQTT: %s", payload);
    } else {
        ESP_LOGW(TAG, "Failed to publish reading: seq=%lu", (unsigned long)reading->seq);
    }
}
