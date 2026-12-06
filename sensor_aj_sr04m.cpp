
#include "sensor_aj_sr04m.h"
#include "config.h"
#include <math.h>
#include <cmath>

// ------------------------------------------
// Take one ultrasonic measurement
// ------------------------------------------

static bool readSingleDistance(float &distanceCm) {

    // Ensure trigger starts LOW
    digitalWrite(PIN_SENSOR_TRIG, LOW);
    delayMicroseconds(3);

    // Send 10 microsecond trigger pulse
    digitalWrite(PIN_SENSOR_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_SENSOR_TRIG, LOW);

    // Measure ECHO pulse duration
    unsigned long duration = pulseIn(
        PIN_SENSOR_ECHO,
        HIGH,
        SENSOR_TIMEOUT_US
    );

    // No valid echo received
    if (duration == 0) {
        return false;
    }

    // Convert pulse duration to distance
    distanceCm =
        (duration * SOUND_VELOCITY_CM_US) / 2.0f;

    // Reject physically implausible readings
    if (!std::isfinite(distanceCm) ||
        distanceCm < 2.0f ||
        distanceCm > 400.0f) {
        return false;
    }

    return true;
}

// ------------------------------------------
// Initialize sensor
// ------------------------------------------

void initializeSensor() {

    pinMode(PIN_SENSOR_TRIG, OUTPUT);
    pinMode(PIN_SENSOR_ECHO, INPUT);

    digitalWrite(PIN_SENSOR_TRIG, LOW);

    Serial.println("[SENSOR] AJ-SR04M initialized");
}

// ------------------------------------------
// Median filtering
// ------------------------------------------

bool readDistanceCm(float &distanceCm) {

    float readings[SENSOR_SAMPLE_COUNT];
    uint8_t validCount = 0;

    for (uint8_t i = 0; i < SENSOR_SAMPLE_COUNT; i++) {

        float reading;

        if (readSingleDistance(reading)) {

            readings[validCount++] = reading;

            Serial.printf(
                "[SENSOR] Reading %u: %.2f cm\n",
                i + 1,
                reading
            );

        } else {

            Serial.printf(
                "[SENSOR] Reading %u: Invalid\n",
                i + 1
            );
        }

        if (i < SENSOR_SAMPLE_COUNT - 1) {
            delay(SENSOR_SAMPLE_INTERVAL_MS);
        }
    }

    // Require at least two valid readings
    if (validCount < 2) {
        Serial.println("[SENSOR] Insufficient valid readings");
        return false;
    }

    // Sort readings in ascending order
    for (uint8_t i = 0; i < validCount - 1; i++) {

        for (uint8_t j = i + 1; j < validCount; j++) {

            if (readings[i] > readings[j]) {

                float temp = readings[i];
                readings[i] = readings[j];
                readings[j] = temp;
            }
        }
    }

    // Calculate median
    if (validCount % 2 == 1) {

        distanceCm = readings[validCount / 2];

    } else {

        distanceCm =
            (readings[validCount / 2 - 1] +
             readings[validCount / 2]) / 2.0f;
    }

    Serial.printf(
        "[SENSOR] Median distance: %.2f cm\n",
        distanceCm
    );

    return true;
}
