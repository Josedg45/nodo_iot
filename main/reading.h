#pragma once

#include <stdint.h>

typedef struct {
    uint32_t seq;
    float temperature;
    int64_t timestamp;
} reading_t;
