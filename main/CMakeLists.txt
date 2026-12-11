idf_component_register(SRCS "main.c" "wifi.c" "meter_task.c" "mqtt_task.c"
                       INCLUDE_DIRS "."
                       REQUIRES modbus_rtu esp_wifi esp_event nvs_flash mqtt driver esp_timer)
