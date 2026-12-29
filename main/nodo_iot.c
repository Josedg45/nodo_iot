#include "esp_log.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "mqtt_client.h"
#include "stdio.h"
#include "esp_netif_sntp.h"
#include "time.h"
#include "nvs.h"

static const char *TAG = "node";

typedef struct {
    uint32_t seq;
    float temperature;
    int64_t timestamp;
} reading_t;

static QueueHandle_t reading_queue;
static esp_mqtt_client_handle_t mqtt_client;
static uint32_t boot_count = 0;

static void sensor_task(void *arg)
{
    uint32_t count = 0;

    while (1) {
        reading_t reading;

        reading.seq = count;
        reading.timestamp = time(NULL);
        uint32_t random_value = esp_random();
        reading.temperature = (random_value % 100) / 10.0f + 20; // Simulated value: 20.0 to 29.9 C

        if (xQueueSend(reading_queue, &reading, 0) != pdPASS) {
            ESP_LOGW(TAG, "Reading lost: seq=%lu (queue full)", (unsigned long)reading.seq);
        }

        vTaskDelay(pdMS_TO_TICKS(5000));
        count++;
    }
}

static void output_task(void *arg)
{
    reading_t reading;

    while (1) {
        BaseType_t ok = xQueueReceive(reading_queue, &reading, portMAX_DELAY);
        if (ok == pdPASS) {
            char payload[128];
            snprintf(payload, sizeof(payload),
                "{\"boot\": %lu, \"seq\": %lu, \"temperature_c\": %.1f, \"ts\": %lld}",
                (unsigned long)boot_count, (unsigned long)reading.seq,
                reading.temperature, (long long)reading.timestamp);

            int msg_id = esp_mqtt_client_publish(mqtt_client, "home/esp32-01/readings", payload, 0, 1, 0);

            if (msg_id >= 0) {
                ESP_LOGI(TAG, "Queued for MQTT: %s", payload);
            } else {
                ESP_LOGW(TAG, "Failed to publish reading: seq=%lu", (unsigned long)reading.seq);
            }
        }
    }
}

static void check_task_created(BaseType_t ok, const char *task_name)
{
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "Failed to create %s", task_name);
    } else {
        ESP_LOGI(TAG, "%s created successfully", task_name);
    }
}

static void init_system(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
}

static void load_boot_count(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open("node", NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_get_u32(handle, "boot_count", &boot_count);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        boot_count = 0;
    } else if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error reading boot count from NVS: %s", esp_err_to_name(err));
        nvs_close(handle);
        return;
    }

    boot_count++;
    err = nvs_set_u32(handle, "boot_count", boot_count);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error writing boot count to NVS: %s", esp_err_to_name(err));
    }

    err = nvs_commit(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error committing NVS changes: %s", esp_err_to_name(err));
    }

    nvs_close(handle);

    ESP_LOGI(TAG, "Boot count: %u", boot_count);

    ESP_LOGI(TAG, "Boot count: %lu", (unsigned long)boot_count);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
            ESP_LOGI(TAG, "WiFi started, connecting...");
            esp_wifi_connect();    
    }else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Disconnected from WiFi, attempting to reconnect...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        esp_netif_sntp_start();
    }
}

static void wifi_init_sta(void)
{
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_NODE_WIFI_SSID,
            .password = CONFIG_NODE_WIFI_PASSWORD,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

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
        default:
            ESP_LOGI(TAG, "MQTT event id: %ld", event_id);
            break;
    }
}

static void mqtt_start(void)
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


static void time_sync_start(void)
{
    ESP_LOGI(TAG, "Starting time sync");
    esp_sntp_config_t sntp_cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    sntp_cfg.start = false;
    ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp_cfg));
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting nodo_iot application...");
    
    init_system();

    load_boot_count();

    ESP_LOGI(TAG, "WiFi SSID: %s", CONFIG_NODE_WIFI_SSID);
    wifi_init_sta();
    time_sync_start();
    mqtt_start();

    reading_queue = xQueueCreate(5, sizeof(reading_t));
    if (reading_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create queue");
        return;
    }

    BaseType_t ok = xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);
    check_task_created(ok, "sensor_task");

    ok = xTaskCreate(output_task, "output_task", 4096, NULL, 4, NULL);
    check_task_created(ok, "output_task");
}
