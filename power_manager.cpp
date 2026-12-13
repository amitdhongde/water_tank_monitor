
#include "power_manager.h"
#include "config.h"

// Shared implementation for ESP8266 and ESP32
#if defined(ESP8266)
    #include <ESP8266WiFi.h>
    extern "C" {
        #include "user_interface.h"
    }
#elif defined(ARDUINO_ARCH_ESP32)
    #include <WiFi.h>
    #include "esp_sleep.h"
#else
    #error "Unsupported board architecture"
#endif

// ------------------------------------------
// Initialize power management
// ------------------------------------------

void initializePowerManager() {

    if (PIN_SENSOR_POWER >= 0) {

        pinMode(PIN_SENSOR_POWER, OUTPUT);

        sensorPowerOff();
    }

    Serial.println("[POWER] Power manager initialized");
}

// ------------------------------------------
// Sensor power ON
// ------------------------------------------

void sensorPowerOn() {

    if (PIN_SENSOR_POWER < 0) {
        Serial.println("[POWER] Sensor switch not installed");
        return;
    }

    digitalWrite(
        PIN_SENSOR_POWER,
        SENSOR_POWER_ON_LEVEL
    );

    Serial.println("[POWER] Sensor power ON");
}

// ------------------------------------------
// Sensor power OFF
// ------------------------------------------

void sensorPowerOff() {

    if (PIN_SENSOR_POWER < 0) {
        return;
    }

    digitalWrite(
        PIN_SENSOR_POWER,
        SENSOR_POWER_ON_LEVEL == HIGH ? LOW : HIGH
    );

    Serial.println("[POWER] Sensor power OFF");
}

// ------------------------------------------
// Enter deep sleep
// ------------------------------------------

void enterDeepSleep() {

    Serial.println("[POWER] Preparing for deep sleep");

    sensorPowerOff();

    Serial.printf(
        "[POWER] Sleeping for %llu seconds\n",
        SLEEP_TIME_US / 1000000ULL
    );

    Serial.flush();

#if defined(ESP8266)

    // ESP8266 requires GPIO16 (D0) connected to RST
    ESP.deepSleep(SLEEP_TIME_US, WAKE_RF_DEFAULT);

#elif defined(ARDUINO_ARCH_ESP32)

    esp_sleep_enable_timer_wakeup(SLEEP_TIME_US);

    esp_deep_sleep_start();

#endif
}
