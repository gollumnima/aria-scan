#include "api_client.h"
#include "time_sync.h"
#include "wifi.h"
#include <stdio.h>
#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "ARIA_API";
static QueueHandle_t pending;

typedef struct {
    air_measurement_t measurement;
    int64_t captured_at;
} pending_measurement_t;

esp_err_t api_client_send_measurement(air_measurement_t measurement)
{
    char json[256];
    char auth_header[sizeof(CONFIG_ARIA_API_TOKEN) + 7];
    if (!measurement_to_json(&measurement, json, sizeof(json))) return ESP_ERR_INVALID_ARG;
    snprintf(auth_header, sizeof(auth_header), "Bearer %s", CONFIG_ARIA_API_TOKEN);
    const esp_http_client_config_t config = {
        .url = CONFIG_ARIA_API_URL,
        .timeout_ms = 15000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return ESP_ERR_NO_MEM;

    esp_err_t err = esp_http_client_set_method(client, HTTP_METHOD_POST);
    if (err == ESP_OK) err = esp_http_client_set_header(client, "Content-Type", "application/json");
    if (err == ESP_OK) err = esp_http_client_set_header(client, "Authorization", auth_header);
    if (err == ESP_OK) err = esp_http_client_set_post_field(client, json, strlen(json));
    if (err == ESP_OK) err = esp_http_client_perform(client);
    if (err == ESP_OK)
    {
        int status = esp_http_client_get_status_code(client);
        if (status >= 200 && status < 300)
        {
            ESP_LOGI(TAG, "Measurement accepted: HTTP %d (PM2.5=%.1f)", status, measurement.pm25);
        }
        else
        {
            ESP_LOGW(TAG, "Measurement rejected: HTTP %d; check endpoint/token/server", status);
            err = ESP_FAIL;
        }
    }
    else
    {
        ESP_LOGW(TAG, "Upload failed: %s", esp_err_to_name(err));
    }
    esp_http_client_cleanup(client);
    return err;
}

static void upload_task(void *arg)
{
    (void)arg;
    bool clock_ready = false;
    while (1)
    {
        pending_measurement_t item;
        // Wait for the first warmed-up reading. The single slot always holds the latest.
        if (xQueuePeek(pending, &item, portMAX_DELAY) != pdTRUE) continue;
        if (wifi_is_connected())
        {
            bool https = strncmp(CONFIG_ARIA_API_URL, "https://", 8) == 0;
            if (https && !clock_ready) clock_ready = time_sync_start();
            // Fetch again after NTP, which can take several seconds.
            if ((!https || clock_ready) && xQueueReceive(pending, &item, 0) == pdTRUE)
            {
                if (esp_timer_get_time() - item.captured_at <= 10000000)
                {
                    // Failure is retried with a fresh sample on the next interval.
                    api_client_send_measurement(item.measurement);
                }
                else
                {
                    ESP_LOGW(TAG, "Skipping stale measurement");
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(CONFIG_ARIA_API_INTERVAL_SECONDS * 1000));
    }
}

esp_err_t api_client_start(void)
{
    if (!CONFIG_ARIA_API_URL[0] || !CONFIG_ARIA_API_TOKEN[0])
    {
        ESP_LOGW(TAG, "API URL/token not configured; sensor output remains enabled");
        return ESP_OK;
    }
    if (strncmp(CONFIG_ARIA_API_URL, "https://", 8) != 0 &&
        strncmp(CONFIG_ARIA_API_URL, "http://", 7) != 0) return ESP_ERR_INVALID_ARG;
    pending = xQueueCreate(1, sizeof(pending_measurement_t));
    if (!pending) return ESP_ERR_NO_MEM;
    if (xTaskCreate(upload_task, "api_upload", 8192, NULL, 4, NULL) != pdPASS)
    {
        vQueueDelete(pending);
        pending = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void api_client_submit(const air_measurement_t *measurement)
{
    if (!pending || !measurement) return;
    pending_measurement_t item = {
        .measurement = *measurement,
        .captured_at = esp_timer_get_time(),
    };
    xQueueOverwrite(pending, &item);
}
