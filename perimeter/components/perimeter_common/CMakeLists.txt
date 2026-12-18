idf_component_register(
    SRCS
        "perimeter_protocol.c"
        "perimeter_espnow.c"
    INCLUDE_DIRS "include"
    REQUIRES
        esp_wifi
        freertos
)
