idf_component_register(
    SRCS "block_ads.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES wifi_manager dns_server esp_system freertos log
)