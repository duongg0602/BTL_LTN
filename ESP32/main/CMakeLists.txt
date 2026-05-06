idf_component_register(SRCS "Src/main.c" "Src/BLE_WIFI.c" "Src/TCP_IP.c" "Src/HTTP.c" "Src/uart.c"
                       INCLUDE_DIRS "Inc"
                       REQUIRES nvs_flash bt esp_wifi esp_driver_gpio freertos coreHTTP lwip esp_driver_uart)