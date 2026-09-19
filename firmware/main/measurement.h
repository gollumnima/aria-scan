#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct
{
    float pm25;
    float pm10;
    float temperature;
    float humidity;
} air_measurement_t;

bool measurement_from_pms5003t(const uint8_t *frame, size_t size, air_measurement_t *out);
bool measurement_to_json(const air_measurement_t *measurement, char *out, size_t size);
