#pragma once

#include "reading.h"

void node_mqtt_start(void);
void node_mqtt_publish_reading(const reading_t *reading);
