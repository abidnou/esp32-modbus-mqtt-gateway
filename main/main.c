/*
 * ESP32 Modbus RTU -> MQTT gateway (ESP-IDF v5, FreeRTOS)
 *
 *   meter_task (core 1, prio 5): polls an RS-485 energy meter over Modbus RTU
 *   mqtt_task  (core 0, prio 4): publishes JSON over Wi-Fi, buffers while offline
 *   Wi-Fi/MQTT events drive an event group; the latest reading travels through a
 *   length-1 queue written with xQueueOverwrite (the newest value always wins).
 */
#include "nvs_flash.h"
#include "esp_log.h"
#include "gateway.h"

EventGroupHandle_t g_events;
QueueHandle_t      g_readings;

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    g_events   = xEventGroupCreate();
    g_readings = xQueueCreate(1, sizeof(meter_reading_t));
    configASSERT(g_events && g_readings);

    wifi_start();

    /* Measurement on core 1 (APP CPU), networking on core 0 (PRO CPU, with the Wi-Fi stack) */
    xTaskCreatePinnedToCore(meter_task, "meter", 4096, NULL, 5, NULL, 1);
    xTaskCreatePinnedToCore(mqtt_task,  "mqtt",  6144, NULL, 4, NULL, 0);
    ESP_LOGI("main", "gateway started");
}
