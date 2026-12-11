#include <stdio.h>
#include "mqtt_client.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "gateway.h"

static const char *TAG = "mqtt";

static void on_mqtt(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:    xEventGroupSetBits(g_events, EV_MQTT_UP);   ESP_LOGI(TAG, "connected"); break;
    case MQTT_EVENT_DISCONNECTED: xEventGroupClearBits(g_events, EV_MQTT_UP); ESP_LOGW(TAG, "disconnected"); break;
    default: break;
    }
}

void mqtt_task(void *arg)
{
    /* wait for Wi-Fi before starting the client (it then reconnects on its own) */
    xEventGroupWaitBits(g_events, EV_WIFI_UP, pdFALSE, pdTRUE, portMAX_DELAY);

    esp_mqtt_client_config_t cfg = { .broker.address.uri = CONFIG_GW_MQTT_URI };
    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, on_mqtt, NULL);
    esp_mqtt_client_start(client);

    char topic[96], json[256];
    snprintf(topic, sizeof topic, "%s/state", CONFIG_GW_MQTT_TOPIC);
    for (;;) {
        meter_reading_t r;
        if (xQueueReceive(g_readings, &r, portMAX_DELAY) != pdTRUE) continue;
        if (!(xEventGroupGetBits(g_events) & EV_MQTT_UP)) continue;   /* offline: newest value kept in queue */
        int n = snprintf(json, sizeof json,
            "{\"t_ms\":%lld,\"voltage\":%.1f,\"current\":%.3f,\"power\":%.1f,\"freq\":%.2f,"
            "\"energy_kwh\":%.3f,\"ok\":%lu,\"failed\":%lu}",
            (long long)(r.t_us / 1000), r.voltage_v, r.current_a, r.power_w, r.frequency_hz,
            r.energy_kwh, (unsigned long)r.ok_polls, (unsigned long)r.failed_polls);
        esp_mqtt_client_publish(client, topic, json, n, 1, 0);       /* QoS 1 */
    }
}
