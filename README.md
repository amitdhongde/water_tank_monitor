# Water Tank Monitor

An IoT-based water tank monitoring system built using ESP32, an ultrasonic distance sensor, MQTT, and Home Assistant.

The project is designed with a modular architecture so that additional sensors, communication protocols, and external integrations can be added without tightly coupling the firmware components.

## 1. Project Overview

The Water Tank Monitor measures the water level in a cylindrical tank using an AJ-SR04M waterproof ultrasonic sensor.

The measured distance is converted into:
- Water level percentage.
- Water volume in litres.
- Sensor-to-water distance in centimetres.

Measurements are published to an MQTT broker and consumed by Home Assistant for monitoring and visualization.

### Key objectives

- Accurate and reliable water-level measurement.
- Modular and maintainable firmware.
- MQTT-based communication.
- Home Assistant integration.
- Visual system status using an onboard RGB LED.
- Reliable periodic monitoring using the current continuously powered USB installation.
- Support for multiple independently identified tanks, each with its own MQTT topics and Home Assistant device.
- Home Assistant-managed device registration, tank configuration, and water-level alert presentation.
- Low-power operation remains a future option for a possible solar-powered deployment.
- Extensible architecture for additional sensors and external integrations.

## 2. Hardware

### Current development hardware

| Component | Description |
|---|---|
| Microcontroller | ESP32-C6-DevKitM-1-N4 |
| Ultrasonic sensor | AJ-SR04M waterproof ultrasonic sensor |
| Inlet supply sensor | Optional XKC-Y26S-V non-contact liquid detector |
| Sensor operating voltage | 5V |
| Sensor interface | Trigger/Echo, Mode 1 |
| Communication | Wi-Fi |
| Messaging protocol | MQTT |
| Status indicator | Onboard addressable RGB LED |
| Home automation | Home Assistant |
| MQTT broker | Eclipse Mosquitto |

The earlier ESP8266 prototype was used to validate the sensor, measurement calculations, MQTT communication, and Home Assistant integration.

The ESP32-C6 is the current development platform.

### Important electrical considerations

- The AJ-SR04M operates at 5V.
- The sensor ECHO output must be voltage-divided before connecting to an ESP32-C6 GPIO.
- Never connect a 5V ECHO signal directly to an ESP32-C6 GPIO.
- Verify GPIO assignments against the exact development board revision.
- The optional XKC-Y26S-V is powered from the regulated 5V rail. Its digital output is connected to GPIO6 through an external voltage divider: 10 kΩ from the XKC yellow signal wire to GPIO6, and 20 kΩ from GPIO6 to GND.
- The 20 kΩ resistor also provides a defined LOW level when the XKC sensor is disconnected. The GPIO is configured as `INPUT`; do not enable the internal pull-down in this wiring arrangement.
- The XKC sensor is optional and controlled by `ENABLE_XKC_SENSOR` in `config.h`.

## 3. Tank Configuration

Tank geometry and calibration are configured independently for each tank through Home Assistant. The values below describe the original Parking Drinking Water Tank configuration; do not assume they apply to every tank.

The current monitored tanks are:
- **Parking Drinking Water Tank** — operational.
- **Terrace Water Tank** — operational.
- **Parking Gardening Water Tank** — planned.

The current tanks are cylindrical.

| Parameter | Value |
|---|---:|
| Tank diameter | 100 cm |
| Physical tank height | 70 cm |
| Full-water distance | 25 cm |
| Empty-water distance | 65 cm |
| Usable water depth | 40 cm |
| Usable water capacity | 314.16 litres (Parking Drinking Water Tank configuration) |

### Water level calculation

The water level percentage is calculated as:

`Level (%) = ((Empty Distance - Measured Distance) / Usable Depth) × 100`

The result is constrained between 0% and 100%.

### Water volume calculation

`Volume (litres) = Tank Capacity × Level Percentage / 100`

For the current configuration:

`Tank Capacity = π × Radius² × Usable Depth / 1000`

The usable capacity is approximately 314.16 litres.

## 4. Software Architecture

The firmware follows a modular design.

Each module has a clearly defined responsibility and communicates through its public interfaces.

### Project structure

```text
water_tank_monitor/
│
├── water_tank_monitor.ino
│
├── config.h
├── arduino_secrets.h.example  # Tracked credentials template
├── arduino_secrets.h          # Local file; do not commit
│
├── rgb_status.h
├── rgb_status.cpp
│
├── sensor_aj_sr04m.h
├── sensor_aj_sr04m.cpp
│
├── sensor_xkc_y26v.h
├── sensor_xkc_y26v.cpp
│
├── water_calculator.h
├── water_calculator.cpp
│
├── wifi_manager.h
├── wifi_manager.cpp
│
├── mqtt_manager.h
├── mqtt_manager.cpp
│
├── power_manager.h
└── power_manager.cpp
```

### Module responsibilities

| Module | Responsibility |
|---|---|
| `water_tank_monitor.ino` | Main application and measurement-cycle orchestration |
| `config.h` | Hardware configuration, compile-time feature switches and system settings |
| `arduino_secrets.h` | Wi-Fi and MQTT credentials |
| `rgb_status` | RGB LED initialization and status indication |
| `sensor_aj_sr04m` | Ultrasonic sensor readings and filtering |
| `sensor_xkc_y26v` | Optional inlet liquid detection using the XKC-Y26S-V |
| `water_calculator` | Water level and volume calculations |
| `wifi_manager` | Wi-Fi connection management |
| `mqtt_manager` | MQTT communication and Home Assistant discovery |
| `power_manager` | Sensor power management and deep sleep |

### Architecture principle

**The main application owns system status decisions.**

Individual modules must not directly control the RGB LED.

For example:
- The Wi-Fi module handles Wi-Fi connectivity.
- The MQTT module handles MQTT connectivity and publishing.
- The sensor module handles sensor measurements.
- The main application determines the current system status and updates the RGB LED accordingly.

This keeps the modules independent and avoids tightly coupled application logic.

## 5. RGB Status Indicator

The onboard addressable RGB LED provides a visual indication of the system's operating condition.

The LED is controlled through the Adafruit NeoPixel library.

### Hardware configuration

RGB configuration is centralized in `config.h`.

```cpp
// RGB LED configuration
constexpr uint8_t RGB_LED_PIN = 8;
constexpr uint8_t RGB_LED_COUNT = 1;
constexpr uint8_t RGB_LED_BRIGHTNESS = 10;
```

The current LED configuration uses:
- GPIO: 8
- LED count: 1
- Protocol: WS2812-compatible NeoPixel
- Colour order: GRB
- Brightness: 10

Brightness is configurable centrally and should not be hardcoded inside the RGB implementation.

### Status colour definitions

| Status | Colour | Meaning |
|---|---|---|
| `HEALTHY` | Green | Measurement completed and MQTT data published successfully |
| `WIFI_CONNECTING` | Blue | Connecting to Wi-Fi |
| `MQTT_CONNECTING` | Purple | Connecting to MQTT |
| `MEASURING` | Yellow | Sensor measurement in progress |
| `ERROR` | Red | Critical sensor or communication failure |
| `OFF` | LED off | Device sleeping or indicator inactive |

### RGB module interface

The public interface is defined in `rgb_status.h`.

```cpp
enum class SystemStatus {
    OFF,
    MEASURING,
    WIFI_CONNECTING,
    MQTT_CONNECTING,
    HEALTHY,
    ERROR
};

void initializeRGB();
void setRGBStatus(SystemStatus status);
void turnRGBOff();
```

### RGB design rules

1. The RGB module is responsible only for displaying colours.
2. The main application decides which status should be displayed.
3. Status colours are mapped centrally in `rgb_status.cpp`.
4. Brightness is controlled through `config.h`.
5. Critical errors take priority over normal operating indications.
6. The RGB LED should be switched off before entering deep sleep.

### Water-level alerts (Home Assistant)

Water-level warning and critical states are evaluated and presented in Home Assistant. They are not implemented in the ESP32 firmware and do not control the ESP32 RGB indicator.

| Water level | Status |
|---|---|
| Above 40% | Normal |
| Above 20% and up to 40% (inclusive) | Warning |
| 20% or below | Critical |

The 40% warning threshold is supplied through the existing per-tank configuration managed by Home Assistant. The critical boundary is currently 20%. Home Assistant owns the alert entities, dashboard presentation, and visual styling.

## 6. Measurement Cycle

The intended measurement cycle is:

```text
        Wake / Start
             |
             v
       Initialize RGB
             |
             v
     Measure Water Level
        (Yellow)
             |
             v
     Calculate Water Level
             |
             v
      Connect to Wi-Fi
          (Blue)
             |
             v
      Connect to MQTT
         (Purple)
             |
             v
      Publish Water Data
             |
             v
       Publication OK?
          /       \
        Yes        No
         |          |
         v          v
      Green        Red
         |
         v
    Disconnect Network
         |
         v
      Wait / Sleep
```

The exact status transition sequence is controlled by the main application.

A failed measurement or connection must not be reported as a successful measurement cycle.

## 7. MQTT Integration

The system communicates with the MQTT broker using the PubSubClient library.

### Broker configuration

The current development broker is hosted on the Raspberry Pi.

| Parameter | Value |
|---|---|
| Broker | Raspberry Pi |
| LAN address | 192.168.0.104 |
| Port | 1883 |
| Protocol | MQTT |
| Registration topic | `water_tank/devices/register` |
| Device config topic | `water_tank/devices/{unique_id}/config` |
| Device status topic | `water_tank/devices/{unique_id}/status` |
| Device state topic | `water_tank/devices/{unique_id}/state` |
| Device inlet supply topic | `water_tank/devices/{unique_id}/supply` |

Credentials are stored in `arduino_secrets.h` and must not be committed to a public repository. The repository provides a template named `arduino_secrets.h.example`. Before building the project, rename (or copy) `arduino_secrets.h.example` to `arduino_secrets.h` and populate the new file with your own Wi-Fi and MQTT credentials. Keep `arduino_secrets.h` out of version control; only the example template should be committed.

### Device identity and topics

Each ESP32 publishes using its hardware-derived unique ID. This keeps each tank's telemetry and configuration separate.

For example, the Terrace Water Tank uses hardware ID `9888E072295C` and the following topics:

- `water_tank/devices/9888E072295C/config`
- `water_tank/devices/9888E072295C/status`
- `water_tank/devices/9888E072295C/state`
- `water_tank/devices/9888E072295C/supply` (optional XKC inlet status)

The device announces itself on `water_tank/devices/register` when it wakes. The registration announcement includes its unique ID, MAC address, model, firmware version, and current registration status.

Home Assistant publishes the device configuration to the per-device config topic as a retained MQTT message. The ESP32 subscribes on wake, applies a newer configuration, and stores the configuration in NVS so it is available after deep sleep.

### State payload

The current telemetry structure is:

```json
{
  "distance_cm": 33.48,
  "level_percent": 78.80,
  "volume_litres": 247.55
}
```

### Optional XKC inlet supply status

When `ENABLE_XKC_SENSOR` is enabled for an ESP32 build, the firmware reads the XKC-Y26S-V independently of the AJ-SR04M tank-level measurement. It publishes a retained Boolean text payload (`true` or `false`) to `water_tank/devices/{unique_id}/supply`. This publication is independent of ultrasonic measurement validity, provided MQTT is connected.

MQTT Discovery registers a Home Assistant binary sensor named **Water Supply Available** as part of the corresponding tank device. `true` means liquid is detected at the inlet sensor; `false` means liquid is not detected. The sensor is optional: when disabled at compile time, the firmware does not initialize, read, publish, or discover the XKC sensor.

### Home Assistant integration

MQTT Discovery creates a separate Home Assistant device for each configured tank. Each device has its own distance, level, and volume entities. Entity IDs are based on the tank/device naming configured in Home Assistant; avoid assuming a single shared `water_tank` entity set.

Home Assistant is the source of the tank-specific configuration, including tank identity/name, area, calibration distances, warning threshold, measurement interval, configuration version, and registration status.

The ESP32 reports the configuration version it has applied. Retained configuration allows a device to receive its current settings after waking and reconnecting.

### Registration status

The device registration status is managed in Home Assistant and included in the retained device configuration. The firmware stores the status in NVS and includes the current value in its registration announcement on subsequent wake cycles.

Supported status values currently used by the integration:

| Status | Meaning |
|---|---|
| `pending` | Device has not yet been registered to a tank in Home Assistant. |
| `registered` | Device is registered and assigned to a tank. |
| `disabled` | Device is administratively marked as disabled in Home Assistant. |

The `pending`, `registered`, and `disabled` transitions have been tested on the Terrace ESP32-C6, including persistence across deep sleep.

**Current `disabled` behaviour:** it is presently an administrative registration status only. The ESP32 continues to publish discovery, take measurements, and publish telemetry while its status is `disabled`. The project TODO is to decide whether a future implementation should suppress any of these activities when disabled. Do not assume disabled currently shuts down the device.

## 8. Main Application Responsibilities

The main application coordinates the different modules.

It is responsible for:

- Initializing hardware modules.
- Starting a measurement cycle.
- Controlling RGB status transitions.
- Reading sensor measurements.
- Calculating water level and volume.
- Connecting to Wi-Fi.
- Connecting to MQTT.
- Publishing telemetry.
- Handling failures.
- Initiating power-management operations.

The main application should not duplicate the implementation logic already owned by individual modules.

## 9. Power Management

The current ESP32-C6 firmware uses a 60-second deep-sleep interval. The unit is currently intended to run from a continuous 5V USB power adapter.

Deep sleep is implemented and has been tested successfully. It is retained even though the current installation uses continuous USB power.

After the hardware is assembled and live testing is complete, the planned interval is five minutes (300 seconds). This interval change will be made after those tests rather than during the current development baseline.

The current measurement and sleep sequence is:

1. Wake the ESP32-C6.
2. Perform sensor measurement.
3. Calculate water level.
4. Connect to Wi-Fi and MQTT.
5. Publish telemetry.
6. Disconnect MQTT and Wi-Fi.
7. Turn off the RGB LED and sensor power.
8. Enter ESP32-C6 timer-based deep sleep.
9. Wake after the configured interval and restart the measurement cycle.

The current configured interval is 60 seconds. The planned post-assembly interval is 300 seconds (five minutes).

Battery sizing and solar-panel selection are outside the scope of the current USB-powered installation and can be revisited if a solar-powered version is pursued.

## 10. Development Status

### Validated functionality

- [x] ESP32-C6 board detected by Arduino IDE.
- [x] Espressif ESP32 Arduino core 3.3.12 installed.
- [x] USB Serial/JTAG communication working.
- [x] Firmware upload successful.
- [x] Serial Monitor working at 115200 baud.
- [x] Basic LED blinking test successful.
- [x] RGB LED colour control and reduced brightness tested.
- [x] RGB status indications integrated into the measurement cycle.
- [x] ESP32-C6 AJ-SR04M sensor readings and water-level calculations tested.
- [x] ESP32-C6 Wi-Fi and MQTT publishing working.
- [x] Home Assistant MQTT discovery and sensor integration established.
- [x] Per-device MQTT topics and separate Home Assistant devices implemented for Parking Drinking Water Tank and Terrace Water Tank.
- [x] Home Assistant-managed, retained per-device configuration implemented.
- [x] Device configuration persistence in ESP32-C6 NVS verified across deep sleep.
- [x] Registration status (`pending`, `registered`, `disabled`) reporting and NVS persistence tested on the Terrace Tank, including transitions to and from `disabled`.
- [x] Integrated measurement, publishing, and status-indication cycle working on both monitored tanks.
- [x] Optional XKC-Y26S-V inlet sensor integrated on GPIO6 with external voltage divider and pull-down resistor.
- [x] XKC inlet status published independently through a retained per-device MQTT topic.
- [x] Home Assistant MQTT discovery creates the XKC Water Supply Available binary sensor under the corresponding tank device.
- [x] XKC input verified with the sensor connected using the external voltage divider and `INPUT` mode.
- [x] ESP32-C6 timer-based deep sleep implemented and tested with the current 60-second interval.

### Current development work

- [ ] Verify the XKC disconnected-input LOW state after the final external pull-down wiring change.
- [ ] Assemble the hardware into its final installation.
- [ ] Perform live tests after assembly, including sensor readings, MQTT updates, Wi-Fi reliability, and RGB status indications.
- [ ] After live testing, change the deep-sleep interval from 60 seconds to five minutes.
- [ ] Integrate the Parking Gardening Water Tank when its sensor installation is ready.

### Project TODOs and future enhancements

- [ ] Implement and verify Home Assistant three-state water-level alerts (Normal, Warning, Critical) for each tank using the agreed thresholds.
- [ ] Keep the 40% warning threshold driven by the existing per-tank configuration; maintain the 20% critical boundary in Home Assistant.
- [ ] Optionally install HACS `card-mod` and apply orange warning and red critical backgrounds to the dashboard alert cards (deferred; existing alerts work without this styling).
- [ ] Define the intended behaviour of `disabled`: decide whether it should suppress Home Assistant discovery, sensor measurements, MQTT telemetry, or some combination. Current behaviour is administrative status only; do not change it until the requirement is agreed.
- [ ] Add MQTT availability and device-health reporting.
- [ ] Improve failure recovery and retry handling.
- [ ] Add battery-voltage monitoring if a battery-powered version is pursued.
- [ ] Add solar charging and battery management if a solar-powered version is pursued.
- [ ] Build a general-purpose IoT integration gateway.
- [ ] Integrate additional sensors.

## 11. Development Principles

The following principles guide future development:

1. **Modularity:** Each component should have a clearly defined responsibility.
2. **Separation of concerns:** Business logic, hardware control and communication must remain independent.
3. **Configuration-driven design:** Hardware settings belong in `config.h`; tank-specific warning thresholds are managed through Home Assistant configuration.
4. **Security:** Credentials and secrets must remain outside source-controlled configuration.
5. **Portability:** Where practical, shared modules should support ESP8266 and ESP32 architectures.
6. **Reliability:** Validate sensor readings and communication results before reporting success.
7. **Power efficiency:** Avoid unnecessary LED illumination, sensor operation and network activity.
8. **Incremental development:** Test each module independently before integrating it into the main application.

## 12. Libraries and Dependencies

Current and intended dependencies:

| Library | Purpose |
|---|---|
| Adafruit NeoPixel | RGB LED control |
| PubSubClient | MQTT communication |
| ESP32 Arduino Core | ESP32-C6 hardware and Wi-Fi support |

Library versions should be recorded and validated as the project evolves.

---

**Project direction:** Build a reliable, modular, multi-tank IoT water-monitoring system, currently powered by continuous 5V USB adapters, with Home Assistant as the local monitoring and device-configuration platform and MQTT as the communication backbone. Each tank is independently identified and represented as a separate Home Assistant device. The architecture should remain extensible enough to support additional tanks, sensors, and external integration services without redesigning the firmware. A solar-powered deployment may be considered separately in the future.
