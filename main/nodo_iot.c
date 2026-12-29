#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "node_mqtt.h"
#include "node_sensor.h"
#include "node_storage.h"
#include "node_time.h"
#include "node_wifi.h"
#include "reading.h"

static const char *TAG = "node";

static QueueHandle_t reading_queue;

static void output_task(void *arg)
{
    reading_t reading;

    while (1) {
        BaseType_t ok = xQueueReceive(reading_queue, &reading, portMAX_DELAY);
        if (ok == pdPASS) {
            node_mqtt_publish_reading(&reading);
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

void app_main(void)
{
    ESP_LOGI(TAG, "Starting nodo_iot application...");

    init_system();

    node_storage_load_boot_count();

    ESP_LOGI(TAG, "WiFi SSID: %s", CONFIG_NODE_WIFI_SSID);
    node_wifi_start();
    node_time_init();
    node_time_start();
    node_mqtt_start();

    reading_queue = xQueueCreate(5, sizeof(reading_t));
    if (reading_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create queue");
        return;
    }

    BaseType_t ok = node_sensor_start(reading_queue);
    check_task_created(ok, "sensor_task");

    ok = xTaskCreate(output_task, "output_task", 4096, NULL, 4, NULL);
    check_task_created(ok, "output_task");
}
