# ESP32 Modbus RTU to MQTT Gateway

*Personal project by Nour Abid · C · ESP-IDF · FreeRTOS · Modbus · MQTT*

Reads an energy meter over RS-485 / Modbus RTU and publishes the measurements as JSON over MQTT. Built on ESP-IDF and FreeRTOS, with its own Modbus RTU master.

![Architecture](images/architecture.png)

## Code

`main/` application tasks (Wi-Fi, meter polling, MQTT) · `components/modbus_rtu/` Modbus RTU master.
