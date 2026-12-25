
#ifndef CONFIG_H
#define CONFIG_H

// Enable or disable the optional XKC-Y26S-V inlet supply sensor.
// Set to 0 to compile without the XKC sensor.
#define ENABLE_XKC_SENSOR 1

#include <Arduino.h>

// ==========================================
// ESP32-C6 GPIO configuration
// ==========================================
#if defined(ESP8266)

    constexpr uint8_t PIN_SENSOR_TRIG = 14; // GPIO14 (D5)
    constexpr uint8_t PIN_SENSOR_ECHO = 12; // GPIO12 (D6)

#elif defined(ARDUINO_ARCH_ESP32)

    constexpr uint8_t PIN_SENSOR_TRIG = 4;  // GPIO4
    constexpr uint8_t PIN_SENSOR_ECHO = 5;  // GPIO5
    constexpr uint8_t PIN_SENSOR_XKC = 6;   // GPIO6 (XKC-Y26S-V sensor)

#else
    #error "Unsupported board architecture"
#endif

// Keep disabled until the sensor power switch
// (MOSFET/load switch) is physically installed.
constexpr int8_t PIN_SENSOR_POWER = -1;

constexpr uint8_t SENSOR_POWER_ON_LEVEL = HIGH;

// ==========================================
// RGB LED configuration
// ==========================================
constexpr uint8_t RGB_LED_PIN = 8;
constexpr uint8_t RGB_LED_COUNT = 1;
constexpr uint8_t RGB_LED_BRIGHTNESS = 10;

// ==========================================
// AJ-SR04M configuration
// ==========================================

constexpr uint32_t SENSOR_TIMEOUT_US = 30000UL;
constexpr float SOUND_VELOCITY_CM_US = 0.03434f;

constexpr uint8_t SENSOR_SAMPLE_COUNT = 3;
constexpr uint16_t SENSOR_SAMPLE_INTERVAL_MS = 100;

// ==========================================
// Tank configuration
// ==========================================

// Cylindrical tank
constexpr float TANK_DIAMETER_CM = 100.0f;

// Calibrated sensor distances
constexpr float DISTANCE_FULL_CM = 25.0f;
constexpr float DISTANCE_EMPTY_CM = 65.0f;

// Usable water depth
constexpr float USABLE_WATER_DEPTH_CM =
    DISTANCE_EMPTY_CM - DISTANCE_FULL_CM;

// Tank radius
constexpr float TANK_RADIUS_CM = TANK_DIAMETER_CM / 2.0f;

// Usable tank volume in litres
constexpr float TANK_CAPACITY_LITRES =
    (PI * TANK_RADIUS_CM * TANK_RADIUS_CM *
     USABLE_WATER_DEPTH_CM) / 1000.0f;

// Tank threshold percent
constexpr float WATER_WARNING_THRESHOLD_PERCENT = 40.0f;

// ==========================================
// Wi-Fi configuration
// ==========================================

constexpr uint32_t WIFI_TIMEOUT_MS = 30000UL;

// ------------------------------------------
// MQTT Device Registration
// ------------------------------------------

constexpr char MQTT_REGISTRATION_TOPIC[] =
    "water_tank/devices/register";

// ==========================================
// MQTT configuration
// ==========================================

constexpr char MQTT_BROKER[] = "192.168.0.104";
constexpr uint16_t MQTT_PORT = 1883;

constexpr char MQTT_CLIENT_ID[] =
    "water_tank_monitor_01";

constexpr uint16_t MQTT_BUFFER_SIZE = 1024;
constexpr uint32_t MQTT_CONNECT_TIMEOUT_MS = 10000UL;

// ==========================================
// Power management
// ==========================================

// Measurement interval: 60 seconds
constexpr uint64_t SLEEP_TIME_US = 60ULL * 1000000ULL;

#endif
