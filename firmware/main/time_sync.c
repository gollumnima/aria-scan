#include "time_sync.h"
#include <time.h>
#include <sys/time.h>
#include "esp_log.h"
#include "esp_netif_sntp.h"

static const char *TAG = "ARIA_TIME";

void time_sync_start(void)
{
    ESP_LOGI(TAG, "Starting time synchronization...");

    esp_sntp_config_t config =
        ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");

    esp_netif_sntp_init(&config);

    esp_err_t err =
        esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000));

    if (err == ESP_OK)
    {
        time_t now;
        struct tm timeinfo;

        time(&now);
        localtime_r(&now, &timeinfo);

        ESP_LOGI(
            TAG,
            "Time synchronized: %04d-%02d-%02d %02d:%02d:%02d",
            timeinfo.tm_year + 1900,
            timeinfo.tm_mon + 1,
            timeinfo.tm_mday,
            timeinfo.tm_hour,
            timeinfo.tm_min,
            timeinfo.tm_sec);
    }
    else
    {
        ESP_LOGW(TAG, "NTP failed. Using temporary fallback time.");

        struct timeval tv = {
            .tv_sec = 1786428000,
            .tv_usec = 0,
        };

        settimeofday(&tv, NULL);

        time_t now;
        struct tm timeinfo;

        time(&now);
        gmtime_r(&now, &timeinfo);

        ESP_LOGI(
            TAG,
            "Actual system time: %04d-%02d-%02d %02d:%02d:%02d UTC",
            timeinfo.tm_year + 1900,
            timeinfo.tm_mon + 1,
            timeinfo.tm_mday,
            timeinfo.tm_hour,
            timeinfo.tm_min,
            timeinfo.tm_sec);
    }
}