#include "mock_sensor.h"

air_measurement_t mock_sensor_read(void)
{
    air_measurement_t measurement = {
        .pm25 = 12.0,
        .pm10 = 21.0,
        .temperature = 24.3,
        .humidity = 48.0,
    };

    return measurement;
}