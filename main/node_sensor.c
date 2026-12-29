#include "node_sensor.h"
#include "reading.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"
#include <time.h>

static const char *TAG = "node_sensor";

static QueueHandle_t reading_queue;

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

BaseType_t node_sensor_start(QueueHandle_t queue)
{
    reading_queue = queue;
    return xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, NULL);
}
