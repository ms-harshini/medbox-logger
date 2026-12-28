# Medicine Box Temperature Logger

An ESP32 that monitors the temperature and humidity of a medicine box, publishes readings over MQTT, and keeps them safe while the network is down.

UpStartInterns Embedded Systems & IoT, Task 03: Network-connected device

## Features

- Publishes readings over WiFi using MQTT
- Retries WiFi and MQTT every 5 seconds after a disconnect
- Buffers up to 100 readings while offline and sends them oldest first
- Timestamps each reading (India time) when it is measured, once the clock has synced
- Flags an alert above 30 °C, including for readings taken while offline

## How it works

`DHT22 → ESP32 → WiFi → MQTT broker → subscriber`

Every reading goes into a ring buffer first. It is removed only after the MQTT library accepts it for sending. If the buffer is full, the oldest reading is dropped.

## Components (simulated in Wokwi)

| Part | Connection |
|---|---|
| ESP32 DevKit C V4 | Main board |
| DHT22 VCC | 3V3 |
| DHT22 GND | GND |
| DHT22 SDA | GPIO 15 |

## MQTT settings

- Broker: `broker.hivemq.com`, port 1883
- Topic: `harshu/medbox/temp`

Sample message:

```json
{"time":"2026-12-28 11:36:05","temp":78.7,"hum":100.0,"alert":true}
```

## How to run

1. Open the folder in VS Code with the PlatformIO and Wokwi extensions.
2. Build the project.
3. Run **Wokwi: Start Simulator**.
4. Subscribe to the topic using the HiveMQ WebSocket client.

To test offline buffering, type `o` in the Wokwi Terminal. This test switch simulates a network failure. Type `o` again to reconnect.

## Evidence

![Readings published over MQTT, with temperature alert](alert.png)

## Limitations

- The buffer is in RAM, so unsent readings are lost if power is cut.
- Messages use QoS 0, so delivery is not confirmed by the broker.
- The broker is public and unencrypted, so it is suitable for a demo only.
