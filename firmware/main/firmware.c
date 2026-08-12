#include "wifi.h"
#include "time_sync.h"
#include "mock_sensor.h"
#include "api_client.h"

#include "esp_err.h"
#include "nvs_flash.h"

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

    // 1. 회사 Wi-Fi 연결
    wifi_init();

    // 2. 인터넷 시간 동기화
    time_sync_start();

    // 3. 가짜 공기질 데이터 생성
    air_measurement_t measurement = mock_sensor_read();

    // 4. ARIA 백엔드로 HTTPS POST
    api_client_send_measurement(measurement);
}