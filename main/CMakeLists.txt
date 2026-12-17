idf_component_register(
    SRCS "block_ads.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES wifi_manager esp_system freertos log
)