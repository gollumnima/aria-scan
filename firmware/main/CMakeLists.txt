idf_component_register(
    SRCS
        "firmware.c"
        "wifi.c"
        "rainbow.c"
        "web_server.c"
        "mock_sensor.c"
        "api_client.c"
        "time_sync.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES
        "render_ca.pem"
)