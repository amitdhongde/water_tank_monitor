
#include "config.h"
#include "device_identity.h"
#include "sensor_aj_sr04m.h"
#include "water_calculator.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "power_manager.h"
#include "rgb_status.h"

// Publish Home Assistant discovery once per boot.
// Mosquitto retains the discovery configurations.
static bool discoveryPublished = false;

// ==========================================
// Perform one measurement cycle
// ==========================================

void runMeasurementCycle() {

    Serial.println();
    Serial.println("================================");
    Serial.println("[SYSTEM] Starting measurement cycle");
    Serial.println("================================");

    // --------------------------------------
    // 1. Read ultrasonic sensor
    // --------------------------------------
    setRGBStatus(SystemStatus::MEASURING);
    float distanceCm = 0.0f;

    if (!readDistanceCm(distanceCm)) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] Sensor measurement failed");
        return;
    }

    // --------------------------------------
    // 2. Calculate water level
    // --------------------------------------

    WaterLevel waterLevel = calculateWaterLevel(distanceCm);

    if (!waterLevel.valid) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] Invalid water level");
        Serial.println("[SYSTEM] Check tank calibration values");

        return;
    }

    Serial.println("[SYSTEM] Water level calculated");

    Serial.printf(
        "[DATA] Distance: %.2f cm\n",
        waterLevel.distanceCm
    );

    Serial.printf(
        "[DATA] Level: %.2f %%\n",
        waterLevel.levelPercent
    );

    Serial.printf(
        "[DATA] Volume: %.2f litres\n",
        waterLevel.volumeLitres
    );

    // --------------------------------------
    // 3. Connect Wi-Fi
    // --------------------------------------
    setRGBStatus(SystemStatus::WIFI_CONNECTING);
    if (!connectWiFi()) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] WiFi connection failed");
        return;
    }

    // --------------------------------------
    // 4. Connect MQTT
    // --------------------------------------
    setRGBStatus(SystemStatus::MQTT_CONNECTING);
    if (!connectMQTT()) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] MQTT connection failed");

        disconnectWiFi();
        return;
    }

    // --------------------------------------
    // 5. Publish device registration
    // --------------------------------------
    // Announce this device to Home Assistant.
    // This is published on every successful MQTT connection.
    // Repeated announcements allow recovery if an earlier
    // QoS 0 registration message was not received.
    if (!publishDeviceRegistration()) {
        Serial.println("[SYSTEM] Device registration announcement failed");
    }

    // --------------------------------------
    // 6. Publish Home Assistant discovery
    // --------------------------------------

    if (!discoveryPublished) {

        if (publishHomeAssistantDiscovery()) {

            discoveryPublished = true;

            Serial.println("[SYSTEM] Discovery configured");

        } else {

            Serial.println("[SYSTEM] Discovery publishing failed");
        }
    }

    // --------------------------------------
    // 7. Publish water tank state
    // --------------------------------------

    if (publishWaterTankState(waterLevel)) {
        Serial.println("[SYSTEM] Water data published");

        if (waterLevel.levelPercent <= WATER_WARNING_THRESHOLD_PERCENT) {
            setRGBStatus(SystemStatus::WATER_WARNING);
        } else {
            setRGBStatus(SystemStatus::HEALTHY);
        }
    } else {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] Water data publishing failed");
    }

    // Allow network writes to complete before disconnecting.
    // PubSubClient uses QoS 0 for publish().
    delay(1500);

    // --------------------------------------
    // 8. Disconnect MQTT and Wi-Fi
    // --------------------------------------

    disconnectMQTT();

    disconnectWiFi();

    Serial.println("[SYSTEM] Measurement cycle completed");
}

// ==========================================
// Setup
// ==========================================

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("[SYSTEM] Water Tank Monitor Starting");

    // Initialize RGB Led Status
    initializeRGB();        

    // Initialize device identity
    if (!initializeDeviceIdentity()) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] Device identity initialization failed");
        delay(1500);
        return;
    }

    // Initialize power manager
    initializePowerManager();

    // Initialize AJ-SR04M
    initializeSensor();

    // Initialize MQTT
    initializeMQTT();

    Serial.println("[SYSTEM] Initialization completed");
}

// ==========================================
// Main loop
// ==========================================

void loop() {
    runMeasurementCycle();

    // Turn off RGB LED
    turnRGBOff();

    Serial.println("[SYSTEM] Waiting 60 seconds");

    // Enter deepsleep
    enterDeepSleep();
}
