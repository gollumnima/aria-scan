#include "web_server.h"

#include "esp_http_server.h"
#include "esp_log.h"

static const char *TAG = "ARIA_WEB";

static esp_err_t root_handler(httpd_req_t *req)
{
    const char *html =
        "<!DOCTYPE html>"
        "<html>"
        "<head>"
        "<meta charset=\"UTF-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
        "<title>ARIA Scan</title>"
        "</head>"
        "<body>"
        "<h1>ARIA Scan</h1>"
        "<p>Hello ARIA!</p>"
        "<p>ESP32-C5 is online.</p>"
        "</body>"
        "</html>";

    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);

    return ESP_OK;
}

void web_server_start(void)
{
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    config.server_port = 8080;

    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_uri_t root = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = root_handler,
            .user_ctx = NULL,
        };

        httpd_register_uri_handler(server, &root);

        ESP_LOGI(TAG, "Web server started.");
    }
    else
    {
        ESP_LOGE(TAG, "Failed to start web server.");
    }
}