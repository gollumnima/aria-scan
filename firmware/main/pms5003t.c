#include "pms5003t.h"
#include "api_client.h"

#include <stdint.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/uart_pins.h"

static const char *TAG = "PMS5003T";

static unsigned read_be16(const uint8_t *data)
{
    return ((unsigned)data[0] << 8) | data[1];
}

void pms5003t_run(void)
{
    const uart_port_t port = UART_NUM_1;
    const uart_config_t config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_param_config(port, &config));
    ESP_ERROR_CHECK(uart_set_pin(port, U0TXD_GPIO_NUM, U0RXD_GPIO_NUM,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(port, 1024, 0, 0, NULL, 0));

    // Plantower: wake the fan, then enable automatic measurement frames.
    const uint8_t wake[] = {0x42, 0x4d, 0xe4, 0x00, 0x01, 0x01, 0x74};
    const uint8_t active[] = {0x42, 0x4d, 0xe1, 0x00, 0x01, 0x01, 0x71};
    uart_write_bytes(port, wake, sizeof(wake));
    vTaskDelay(pdMS_TO_TICKS(100));
    uart_write_bytes(port, active, sizeof(active));

    ESP_LOGI(TAG, "9600 8N1: sensor TX -> RX0/GPIO%d, sensor RX -> TX0/GPIO%d",
             U0RXD_GPIO_NUM, U0TXD_GPIO_NUM);
    ESP_LOGI(TAG, "Warming up for 30 seconds; early readings are marked WARMUP");
    const int64_t started = esp_timer_get_time();
    int64_t last_valid = started;
    int64_t last_warning = started;
    uint8_t frame[32];
    size_t used = 0;
    unsigned received = 0;
    unsigned bad_checksums = 0;

    while (1)
    {
        uint8_t byte;
        int count = uart_read_bytes(port, &byte, 1, pdMS_TO_TICKS(200));
        if (count > 0)
        {
            received++;
            frame[used++] = byte;
            // Slide one byte at a time so noise and partial frames resynchronize.
            while (used > 0 &&
                   (frame[0] != 0x42 ||
                    (used >= 2 && frame[1] != 0x4d) ||
                    (used >= 4 && read_be16(frame + 2) != 28)))
            {
                memmove(frame, frame + 1, --used);
            }
            if (used == sizeof(frame))
            {
                unsigned sum = 0;
                for (size_t i = 0; i < 30; ++i) sum += frame[i];
                if (sum == read_be16(frame + 30))
                {
                    if (frame[29] != 0)
                    {
                        ESP_LOGW(TAG, "Sensor error code: %u", frame[29]);
                    }
                    else
                    {
                        air_measurement_t measurement;
                        if (!measurement_from_pms5003t(frame, sizeof(frame), &measurement))
                        {
                            ESP_LOGW(TAG, "Invalid sensor measurement");
                            used = 0;
                            continue;
                        }
                        last_valid = esp_timer_get_time();
                        ESP_LOGI(TAG, "%sPM2.5=%u ug/m3 | PM1.0=%u | PM10=%u | T=%.1f C | RH=%.1f%%",
                                 last_valid - started < 30000000 ? "WARMUP " : "",
                                 read_be16(frame + 12), read_be16(frame + 10),
                                 read_be16(frame + 14), measurement.temperature,
                                 measurement.humidity);
                        if (last_valid - started >= 30000000)
                        {
                            api_client_submit(&measurement);
                        }
                    }
                    used = 0;
                }
                else
                {
                    bad_checksums++;
                    memmove(frame, frame + 1, sizeof(frame) - 1);
                    used = sizeof(frame) - 1;
                }
            }
        }
        const int64_t now = esp_timer_get_time();
        if (now - last_valid >= 10000000 && now - last_warning >= 10000000)
        {
            ESP_LOGW(TAG, "No valid measurement for 10s (bytes=%u, checksum_errors=%u). Check 5V/GND and crossed TX/RX wiring.",
                     received, bad_checksums);
            last_warning = now;
        }
    }
}
