#include "measurement.h"
#include <math.h>
#include <stdio.h>

static unsigned be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

bool measurement_from_pms5003t(const uint8_t *frame, size_t size, air_measurement_t *out)
{
    if (!frame || !out || size != 32 || frame[0] != 0x42 || frame[1] != 0x4d ||
        be16(frame + 2) != 28 || frame[29] != 0) return false;
    unsigned sum = 0;
    for (size_t i = 0; i < 30; ++i) sum += frame[i];
    if (sum != be16(frame + 30)) return false;
    unsigned raw_temp = be16(frame + 24);
    air_measurement_t result = {
        .pm25 = be16(frame + 12),
        .pm10 = be16(frame + 14),
        .temperature = (raw_temp >= 32768 ? (int)raw_temp - 65536 : (int)raw_temp) / 10.0f,
        .humidity = be16(frame + 26) / 10.0f,
    };
    if (result.humidity > 100.0f) return false;
    *out = result;
    return true;
}

bool measurement_to_json(const air_measurement_t *m, char *out, size_t size)
{
    if (!m || !out || !size || !isfinite(m->pm25) || !isfinite(m->pm10) ||
        !isfinite(m->temperature) || !isfinite(m->humidity) ||
        m->pm25 < 0 || m->pm10 < 0 || m->humidity < 0 || m->humidity > 100) return false;
    int n = snprintf(out, size,
        "{\"device_id\":\"aria-01\",\"pm25\":%.1f,\"pm10\":%.1f,"
        "\"temperature\":%.1f,\"humidity\":%.1f}",
        m->pm25, m->pm10, m->temperature, m->humidity);
    return n >= 0 && (size_t)n < size;
}
