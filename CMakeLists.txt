
idf_component_register(
    SRCS "main.c" "camera.c" "wifi.c" "udp_stream.c"
    INCLUDE_DIRS "."
    REQUIRES esp32_camera  esp_wifi nvs_flash 
)