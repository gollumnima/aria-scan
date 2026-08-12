#ifndef MOCK_SENSOR_H
#define MOCK_SENSOR_H

typedef struct
{
    float pm25;
    float pm10;
    float temperature;
    float humidity;
} air_measurement_t;

air_measurement_t mock_sensor_read(void);

#endif