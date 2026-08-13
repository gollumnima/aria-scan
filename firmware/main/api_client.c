#include "api_client.h"
#include <stdio.h>
#include <string.h>
#include "esp_http_client.h"
#include "esp_log.h"

#define API_URL CONFIG_ARIA_API_URL
#define API_TOKEN CONFIG_ARIA_API_TOKEN

static const char *TAG = "ARIA_API";

void api_client_send_measurement(air_measurement_t measurement)
{
    char json[256];
    char auth_header[256];

    snprintf(
        json,
        sizeof(json),
        "{"
        "\"device_id\":\"aria-01\","
        "\"pm25\":%.1f,"
        "\"pm10\":%.1f,"
        "\"temperature\":%.1f,"
        "\"humidity\":%.1f"
        "}",
        measurement.pm25,
        measurement.pm10,
        measurement.temperature,
        measurement.humidity);

    snprintf(
        auth_header,
        sizeof(auth_header),
        "Bearer %s",
        API_TOKEN);

    esp_http_client_config_t config = {
        .url = API_URL,
    };

    esp_http_client_handle_t client =
        esp_http_client_init(&config);

    if (client == NULL)
    {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return;
    }

    esp_http_client_set_method(
        client,
        HTTP_METHOD_POST);

    esp_http_client_set_header(
        client,
        "Content-Type",
        "application/json");

    esp_http_client_set_header(
        client,
        "Authorization",
        auth_header);

    esp_http_client_set_post_field(
        client,
        json,
        strlen(json));

    ESP_LOGI(TAG, "Sending measurement...");
    ESP_LOGI(TAG, "%s", json);

    esp_err_t err =
        esp_http_client_perform(client);

    if (err == ESP_OK)
    {
        ESP_LOGI(
            TAG,
            "POST successful. HTTP status=%d",
            esp_http_client_get_status_code(client));
    }
    else
    {
        int tls_error = 0;
        int tls_flags = 0;

        esp_http_client_get_and_clear_last_tls_error(
            client,
            &tls_error,
            &tls_flags);

        ESP_LOGE(
            TAG,
            "POST failed: %s",
            esp_err_to_name(err));

        ESP_LOGE(
            TAG,
            "TLS error: 0x%x",
            tls_error);

        ESP_LOGE(
            TAG,
            "TLS cert flags: 0x%x",
            tls_flags);
    }

    esp_http_client_cleanup(client);
}