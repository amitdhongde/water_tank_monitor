
#include "sensor_xkc_y26v.h"
#include "config.h"

// Compile the sensor implementation only when:
// 1. XKC support is enabled.
// 2. The target platform is ESP32.
#if ENABLE_XKC_SENSOR && defined(ARDUINO_ARCH_ESP32)

// ------------------------------------------
// Initialize XKC-Y26S-V sensor
// ------------------------------------------

void initializeXKCSensor() {

    // Configure the sensor output as a digital input.
    // The XKC sensor provides its own output signal.
    pinMode(PIN_SENSOR_XKC, INPUT);

    // Allow the sensor output to stabilize.
    delay(100);

    Serial.println("[SENSOR] XKC-Y26S-V initialized");
}

// ------------------------------------------
// Read inlet water supply availability
// ------------------------------------------

bool readXKCSupplyAvailable() {

    // Read the digital output from the XKC sensor.
    // Normal output polarity:
    // HIGH = liquid detected.
    // LOW  = liquid not detected.
    const bool supplyAvailable =
        digitalRead(PIN_SENSOR_XKC) == HIGH;

    // Log the detected inlet supply condition.
    if (supplyAvailable) {
        Serial.println("[SENSOR] Water detected at inlet");
    } else {
        Serial.println("[SENSOR] No water detected at inlet");
    }

    return supplyAvailable;
}

#endif
