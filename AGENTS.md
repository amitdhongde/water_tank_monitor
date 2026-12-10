# AGENTS.md — Water Tank Monitor

## Project Overview

Develop a modular IoT water tank monitoring system using ESP32-C6, AJ-SR04M ultrasonic sensor, MQTT and Home Assistant.

The project should support future solar-powered operation and additional sensors.

## Hardware

- Current development board: ESP32-C6-DevKitM-1-N4
- Previous prototype: ESP8266
- Ultrasonic sensor: AJ-SR04M, Mode 1, 5V
- Onboard addressable RGB LED: GPIO8 (verify board revision)
- RGB library: Adafruit NeoPixel
- RGB brightness: 10

## Tank Configuration

- Diameter: 100 cm
- Physical height: 70 cm
- Full distance: 25 cm
- Empty distance: 65 cm
- Usable capacity: approximately 314.16 litres

## Architecture

Keep the firmware modular.

- Main application orchestrates the measurement cycle.
- Sensor module handles sensor readings and filtering.
- Water calculator handles water-level and volume calculations.
- Wi-Fi manager handles Wi-Fi connectivity.
- MQTT manager handles MQTT communication and Home Assistant discovery.
- RGB module handles LED initialization and colour display.
- Power manager handles sensor power and sleep operations.
- config.h owns hardware configuration and operational constants.
- arduino_secrets.h owns private credentials.

## RGB Status Scheme

| Status | Colour |
|---|---|
| HEALTHY | Green |
| WIFI_CONNECTING | Blue |
| MQTT_CONNECTING | Purple |
| MEASURING | Yellow |
| ERROR | Red |
| WATER_WARNING | Orange |
| OFF | LED off |

Use SystemStatus enum and these public functions:

- initializeRGB()
- setRGBStatus(SystemStatus status)
- turnRGBOff()

The main application owns all status decisions. Individual modules must not directly control the RGB LED.

RGB hardware settings, including brightness, belong in config.h.

Critical errors must take priority over normal operating indications.

## Development Rules

1. Preserve existing working functionality.
2. Do not rewrite the entire firmware when implementing a small feature.
3. Keep module responsibilities separate.
4. Use config.h for configuration rather than duplicating constants.
5. Never hardcode credentials in source files.
6. Validate sensor readings before calculating water level.
7. Check connection and publishing results before reporting success.
8. Keep ESP8266 and ESP32 conditional compilation where portability is required.
9. Test individual modules before integrating them.
10. Explain files changed and the reason for each change.
11. Do not introduce new dependencies without explaining why.
12. Do not assume hardware pin assignments without checking the board.

## Current Development Priority

1. Complete RGB status module.
2. Test RGB status independently.
3. Integrate RGB status into the main measurement cycle.
4. Validate AJ-SR04M on ESP32-C6.
5. Validate Wi-Fi and MQTT on ESP32-C6.
6. Complete integrated system testing.
7. Implement deep sleep and solar power management.
