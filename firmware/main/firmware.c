#include "wifi.h"
#include "pms5003t.h"
#include "api_client.h"

#include "esp_err.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static void wifi_task(void *arg)
{
    (void)arg;
    wifi_init();
    vTaskDelete(NULL);
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(api_client_start());

    // Sensor output continues even when Wi-Fi is unavailable.
    ESP_ERROR_CHECK(xTaskCreate(wifi_task, "wifi_connect", 4096, NULL, 5, NULL)
                    == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    pms5003t_run();
}
