#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_eap_client.h"
#include "nvs_flash.h"

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT BIT1
#define MAX_RETRY 5

static EventGroupHandle_t wifi_event_group;
static int retry_count = 0;

static const char *TAG = "ARIA_WIFI";

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT &&
        event_id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }

    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        wifi_event_sta_disconnected_t *disconnected =
            (wifi_event_sta_disconnected_t *)event_data;

        ESP_LOGW(TAG, "Disconnected. reason=%d", disconnected->reason);
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);

        if (retry_count < MAX_RETRY)
        {
            esp_wifi_connect();
            retry_count++;

            ESP_LOGI(
                TAG,
                "Wi-Fi reconnecting... (%d/%d)",
                retry_count,
                MAX_RETRY);
        }
        else
        {
            xEventGroupSetBits(
                wifi_event_group,
                WIFI_FAIL_BIT);
            // Continue reconnecting even after the initial wait reports failure.
            esp_wifi_connect();
        }
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *event =
            (ip_event_got_ip_t *)event_data;

        ESP_LOGI(TAG, "Connected!");
        ESP_LOGI(
            TAG,
            "IP address: " IPSTR,
            IP2STR(&event->ip_info.ip));

        retry_count = 0;
        xEventGroupClearBits(wifi_event_group, WIFI_FAIL_BIT);

        xEventGroupSetBits(
            wifi_event_group,
            WIFI_CONNECTED_BIT);
    }
}

bool wifi_is_connected(void)
{
    return wifi_event_group != NULL &&
           (xEventGroupGetBits(wifi_event_group) & WIFI_CONNECTED_BIT) != 0;
}

void wifi_init(void)
{
    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg =
        WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(
        esp_wifi_init(&cfg));

    esp_event_handler_instance_t wifi_handler;
    esp_event_handler_instance_t ip_handler;

    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            &wifi_event_handler,
            NULL,
            &wifi_handler));

    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            &wifi_event_handler,
            NULL,
            &ip_handler));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_ARIA_WIFI_SSID,
        },
    };

    const bool enterprise = strlen(CONFIG_ARIA_WIFI_USERNAME) > 0;
    if (!enterprise)
    {
        memcpy(wifi_config.sta.password,
               CONFIG_ARIA_WIFI_PASSWORD,
               sizeof(CONFIG_ARIA_WIFI_PASSWORD) - 1);
    }

    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA));

    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config));

    if (enterprise)
    {
        // WPA2-Enterprise / EAP 자격정보
        ESP_ERROR_CHECK(
            esp_eap_client_set_identity(
                (const unsigned char *)CONFIG_ARIA_WIFI_USERNAME,
                strlen(CONFIG_ARIA_WIFI_USERNAME)));

        ESP_ERROR_CHECK(
            esp_eap_client_set_username(
                (const unsigned char *)CONFIG_ARIA_WIFI_USERNAME,
                strlen(CONFIG_ARIA_WIFI_USERNAME)));

        ESP_ERROR_CHECK(
            esp_eap_client_set_password(
                (const unsigned char *)CONFIG_ARIA_WIFI_PASSWORD,
                strlen(CONFIG_ARIA_WIFI_PASSWORD)));

        ESP_ERROR_CHECK(
            esp_wifi_sta_enterprise_enable());
    }

    ESP_ERROR_CHECK(
        esp_wifi_start());

    ESP_LOGI(
        TAG,
        "Connecting to Wi-Fi: %s",
        CONFIG_ARIA_WIFI_SSID);

    EventBits_t bits =
        xEventGroupWaitBits(
            wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT)
    {
        ESP_LOGI(TAG, "ARIA is online!");
    }
    else if (bits & WIFI_FAIL_BIT)
    {
        ESP_LOGE(
            TAG,
            "Wi-Fi connection failed.");
    }
}
