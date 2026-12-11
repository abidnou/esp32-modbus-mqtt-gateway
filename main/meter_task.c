/* Polls an Eastron SDM120-compatible meter (input registers, float32, high word first). */
#include <string.h>
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "sdkconfig.h"
#include "modbus_rtu.h"
#include "gateway.h"

#define MB_UART     UART_NUM_2
#define RX_BUF      256
static const char *TAG = "meter";

typedef struct { const char *name; uint16_t reg; } reg_def_t;
static const reg_def_t REGS[] = {
    { "voltage",   0x0000 },
    { "current",   0x0006 },
    { "power",     0x000C },
    { "frequency", 0x0046 },
    { "energy",    0x0156 },
};

static void rs485_init(void)
{
    uart_config_t c = {
        .baud_rate = CONFIG_GW_MB_BAUD, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(MB_UART, RX_BUF, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(MB_UART, &c));
    ESP_ERROR_CHECK(uart_set_pin(MB_UART, CONFIG_GW_UART_TX, CONFIG_GW_UART_RX, CONFIG_GW_UART_RTS, UART_PIN_NO_CHANGE));
    /* RTS drives the transceiver DE/RE pin automatically in half-duplex mode */
    ESP_ERROR_CHECK(uart_set_mode(MB_UART, UART_MODE_RS485_HALF_DUPLEX));
}

/* Reads one float (2 registers). Returns MB_OK or an error code. */
static int read_float(uint16_t reg, float *out)
{
    uint8_t tx[8], rx[16];
    uint16_t regs[2]; uint8_t exc = 0;
    size_t n = mb_build_read(tx, CONFIG_GW_MB_SLAVE_ID, MB_FC_READ_INPUT, reg, 2);
    uart_flush_input(MB_UART);
    uart_write_bytes(MB_UART, tx, n);
    uart_wait_tx_done(MB_UART, pdMS_TO_TICKS(50));
    int len = uart_read_bytes(MB_UART, rx, 9, pdMS_TO_TICKS(200));    /* 9 = 3 + 4 data + 2 CRC */
    if (len < 5) return MB_ERR_SHORT;
    int rc = mb_parse_read(rx, (size_t)len, CONFIG_GW_MB_SLAVE_ID, MB_FC_READ_INPUT, 2, regs, &exc);
    if (rc == MB_ERR_EXCEPT) ESP_LOGW(TAG, "reg 0x%04x: exception %u", reg, exc);
    if (rc == MB_OK) *out = mb_regs_to_float(regs[0], regs[1]);
    return rc;
}

void meter_task(void *arg)
{
    rs485_init();
    meter_reading_t r = { 0 };
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        float v[5]; bool ok = true;
        for (size_t i = 0; i < sizeof REGS / sizeof REGS[0]; i++) {
            int rc = read_float(REGS[i].reg, &v[i]);
            if (rc != MB_OK) { ok = false; ESP_LOGW(TAG, "%s: error %d", REGS[i].name, rc); break; }
            vTaskDelay(pdMS_TO_TICKS(5));           /* inter-frame gap > 3.5 characters */
        }
        if (ok) {
            r.t_us = esp_timer_get_time();
            r.voltage_v = v[0]; r.current_a = v[1]; r.power_w = v[2]; r.frequency_hz = v[3]; r.energy_kwh = v[4];
            r.ok_polls++;
            xQueueOverwrite(g_readings, &r);       /* consumer always gets the newest reading */
        } else {
            r.failed_polls++;
        }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(CONFIG_GW_POLL_MS));
    }
}
