#ifndef GATEWAY_H
#define GATEWAY_H
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

/* One reading of the energy meter (Eastron SDM120-style register map) */
typedef struct {
    int64_t t_us;
    float voltage_v, current_a, power_w, frequency_hz, energy_kwh;
    uint32_t ok_polls, failed_polls;
} meter_reading_t;

#define EV_WIFI_UP   BIT0
#define EV_MQTT_UP   BIT1

extern EventGroupHandle_t g_events;
extern QueueHandle_t      g_readings;     /* meter_task -> mqtt_task, length 1, xQueueOverwrite */

void wifi_start(void);
void meter_task(void *arg);
void mqtt_task(void *arg);

#endif
