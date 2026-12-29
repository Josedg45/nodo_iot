#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

BaseType_t node_sensor_start(QueueHandle_t queue);
