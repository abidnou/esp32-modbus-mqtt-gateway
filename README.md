# ESP32 Modbus RTU → MQTT Gateway

An ESP32 firmware (ESP-IDF v5, FreeRTOS) that reads an industrial **energy meter over RS-485 / Modbus RTU**
and publishes the measurements as **JSON over MQTT** on Wi-Fi. A typical building block for energy
monitoring and Industry 4.0 retrofits.

![architecture](images/architecture.png)

## Highlights

| Area | What is done |
|---|---|
| **Modbus RTU master** | Own implementation in a portable component: CRC-16 (0xA001), request builder, response parser with error codes (CRC, wrong slave, wrong function, length, exception), IEEE-754 float decoding |
| **RS-485** | UART2 in `UART_MODE_RS485_HALF_DUPLEX`; the RTS pin drives the transceiver DE/RE automatically |
| **FreeRTOS** | Two tasks pinned to different cores; length-1 queue written with `xQueueOverwrite` (newest value wins); event group for Wi-Fi/MQTT state; `vTaskDelayUntil` for a jitter-free polling period |
| **Connectivity** | Wi-Fi station with automatic reconnection, MQTT client with QoS 1; publishing pauses while the broker is unreachable |
| **Configuration** | Everything in `idf.py menuconfig` → *Gateway configuration* (SSID, broker, topic, slave ID, baud rate, period, GPIOs) |

## Register map (Eastron SDM120-compatible, input registers, float32)

| Register | Quantity | Unit |
|---|---|---|
| 0x0000 | Voltage | V |
| 0x0006 | Current | A |
| 0x000C | Active power | W |
| 0x0046 | Frequency | Hz |
| 0x0156 | Total active energy | kWh |

Change the `REGS[]` table in `main/meter_task.c` to support another meter.

## Hardware

| ESP32 pin | Connected to |
|---|---|
| GPIO17 (TX) | MAX3485 DI |
| GPIO16 (RX) | MAX3485 RO |
| GPIO4 (RTS) | MAX3485 DE + /RE |
| 3V3 / GND | MAX3485 VCC / GND |

A/B of the transceiver go to the meter's A/B terminals (120 Ω termination at the ends of a long bus).

## Build and flash

```bash
# ESP-IDF v5.3 installed and exported (. $IDF_PATH/export.sh)
idf.py set-target esp32
idf.py menuconfig          # Gateway configuration -> Wi-Fi, broker, pins
idf.py build flash monitor
```

## Example MQTT message

Topic `nourabid/meter1/state`:

```json
{"t_ms":120034,"voltage":230.4,"current":1.812,"power":396.7,"freq":50.01,"energy_kwh":12.351,"ok":58,"failed":0}
```

## Code structure

```
components/modbus_rtu/   portable Modbus RTU master (no ESP-IDF dependency)
main/                    app_main, Wi-Fi, meter_task (RS-485 polling), mqtt_task
CMakeLists.txt, sdkconfig.defaults   ESP-IDF project files
```

## Status / next steps

- [x] Modbus RTU master and MQTT publishing
- [ ] Bench test with a real meter and photos of the setup
- [ ] Store-and-forward buffer in flash while offline
- [ ] Modbus TCP and Home Assistant MQTT discovery

## Author

**Nour Abid**, Electronics & Embedded Systems Engineer · [LinkedIn](https://www.linkedin.com/in/abid-nour/) · [Portfolio](https://nourabid.netlify.app/)
