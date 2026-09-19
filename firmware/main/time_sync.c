#include "time_sync.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"

bool time_sync_start(void)
{
    static bool initialized;
    if (!initialized)
    {
        esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        esp_err_t err = esp_netif_sntp_init(&config);
        if (err != ESP_OK)
        {
            ESP_LOGW("ARIA_TIME", "NTP init failed: %s", esp_err_to_name(err));
            return false;
        }
        initialized = true;
    }
    esp_err_t err = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(10000));
    if (err != ESP_OK)
    {
        ESP_LOGW("ARIA_TIME", "Waiting for real clock sync before HTTPS upload");
        return false;
    }
    ESP_LOGI("ARIA_TIME", "Time synchronized; HTTPS verification enabled");
    return true;
}
