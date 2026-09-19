#ifndef API_CLIENT_H
#define API_CLIENT_H

#include "measurement.h"
#include "esp_err.h"

esp_err_t api_client_start(void);
void api_client_submit(const air_measurement_t *measurement);
esp_err_t api_client_send_measurement(air_measurement_t measurement);

#endif
