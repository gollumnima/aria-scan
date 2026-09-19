#include "measurement.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void checksum(uint8_t *frame)
{
    unsigned sum = 0;
    for (int i = 0; i < 30; ++i) sum += frame[i];
    frame[30] = sum >> 8;
    frame[31] = sum & 255;
}

int main(void)
{
    // CF=1 values intentionally differ from atmospheric values.
    uint8_t frame[32] = {0x42, 0x4d, 0, 28, 0, 90, 0, 91, 0, 92,
                         0, 7, 0, 12, 0, 21};
    frame[24] = 0; frame[25] = 243; // 24.3 C
    frame[26] = 1; frame[27] = 224; // 48.0 %
    checksum(frame);
    air_measurement_t m;
    assert(measurement_from_pms5003t(frame, 32, &m));
    assert(m.pm25 == 12 && m.pm10 == 21);
    assert(fabsf(m.temperature - 24.3f) < 0.001f && m.humidity == 48);
    char json[256];
    assert(measurement_to_json(&m, json, sizeof(json)));
    puts(json); // Consumed by the backend contract test.
    assert(!measurement_to_json(&m, json, 10));
    assert(!measurement_from_pms5003t(frame, 31, &m));
    frame[12] ^= 1;
    assert(!measurement_from_pms5003t(frame, 32, &m));
    frame[12] ^= 1;
    frame[29] = 1; checksum(frame);
    assert(!measurement_from_pms5003t(frame, 32, &m));
    frame[29] = 0;
    frame[24] = 0xff; frame[25] = 0xc9; checksum(frame); // -5.5 C
    assert(measurement_from_pms5003t(frame, 32, &m));
    assert(m.temperature == -5.5f);
    frame[26] = 3; frame[27] = 233; checksum(frame); // 100.1 %
    assert(!measurement_from_pms5003t(frame, 32, &m));
    m.pm25 = NAN;
    assert(!measurement_to_json(&m, json, sizeof(json)));
    return 0;
}
