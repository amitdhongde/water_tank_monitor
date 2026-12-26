
#include "config.h"
#include "device_identity.h"
#include "sensor_aj_sr04m.h"
#include "sensor_xkc_y26v.h"
#include "water_calculator.h"
#include "tank_config_store.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "power_manager.h"
#include "rgb_status.h"

// Indicates whether mandatory device initialization succeeded.
static bool systemInitialized = false;

// Publish Home Assistant discovery once per boot.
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
    // 1. Load the last saved configuration
    // --------------------------------------

    TankConfig tankConfig;

    bool configLoaded = loadTankConfig(tankConfig);

    setActiveTankConfig(tankConfig);

    if (configLoaded) {
        Serial.println("[SYSTEM] Saved configuration loaded");
    } else {
        Serial.println("[SYSTEM] No saved configuration available");
    }

    // --------------------------------------
    // Optional inlet water supply detection
    // --------------------------------------

    #if ENABLE_XKC_SENSOR && defined(ARDUINO_ARCH_ESP32)

        // Read the XKC sensor independently of the
        // ultrasonic tank-level measurement.
        const bool waterSupplyAvailable =
            readXKCSupplyAvailable();

        Serial.printf(
            "[SUPPLY] Inlet water supply: %s\n",
            waterSupplyAvailable ? "Available" : "Unavailable"
        );

    #endif

    // --------------------------------------
    // 2. Connect Wi-Fi
    // --------------------------------------

    bool wifiReady = false;
    bool mqttReady = false;

    setRGBStatus(SystemStatus::WIFI_CONNECTING);

    if (connectWiFi()) {

        wifiReady = true;

        // ----------------------------------
        // 3. Connect MQTT
        // ----------------------------------

        setRGBStatus(SystemStatus::MQTT_CONNECTING);

        if (connectMQTT()) {

            mqttReady = true;

            // ----------------------------------
            // 4. Receive retained configuration
            // ----------------------------------

            Serial.println("[CONFIG] Waiting for retained configuration");

            processMQTTMessages(1500);

            tankConfig = getActiveTankConfig();

            if (isTankConfigLoaded()) {
                configLoaded = true;
                Serial.println("[CONFIG] Active configuration ready");
            }

            // ----------------------------------
            // 5. Publish device registration
            // ----------------------------------

            if (!publishDeviceRegistration()) {
                Serial.println("[SYSTEM] Device registration failed");
            }

            // ----------------------------------
            // 6. Publish Home Assistant discovery
            // ----------------------------------

            if (!discoveryPublished) {

                if (publishHomeAssistantDiscovery()) {
                    discoveryPublished = true;
                    Serial.println("[SYSTEM] Discovery configured");
                } else {
                    Serial.println("[SYSTEM] Discovery publishing failed");
                }
            }

        } else {
            Serial.println("[SYSTEM] MQTT connection failed");
        }

    } else {
        Serial.println("[SYSTEM] WiFi connection failed");
    }

    // --------------------------------------
    // 7. Check configuration availability
    // --------------------------------------

    if (!configLoaded) {
        setRGBStatus(SystemStatus::ERROR);

        Serial.println("[SYSTEM] No valid tank configuration");
        Serial.println("[SYSTEM] Measurement skipped");

    } else {

        // ----------------------------------
        // 8. Read ultrasonic sensor
        // ----------------------------------

        setRGBStatus(SystemStatus::MEASURING);

        float distanceCm = 0.0f;

        if (!readDistanceCm(distanceCm)) {

            setRGBStatus(SystemStatus::ERROR);
            Serial.println("[SYSTEM] Sensor measurement failed");

        } else {

            // ------------------------------
            // 9. Calculate water level
            // ------------------------------

            WaterLevel waterLevel =
                calculateWaterLevel(distanceCm, tankConfig);

            if (!waterLevel.valid) {

                setRGBStatus(SystemStatus::ERROR);
                Serial.println("[SYSTEM] Invalid water level");

            } else {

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

                // ------------------------------
                // 10. Publish water tank state
                // ------------------------------

                if (mqttReady) {

                    if (publishWaterTankState(waterLevel)) {

                        setRGBStatus(SystemStatus::HEALTHY);
                        Serial.println("[SYSTEM] Water data published");

                    } else {

                        setRGBStatus(SystemStatus::ERROR);
                        Serial.println("[SYSTEM] Water data publishing failed");
                    }

                } else {

                    // Measurement still works offline.
                    Serial.println("[SYSTEM] Offline: measurement not published");

                    // Water-level alerts are handled by Home Assistant.
                    setRGBStatus(SystemStatus::HEALTHY);
                }
            }
        }
    }

    // --------------------------------------
    // Publish optional inlet supply status
    // --------------------------------------

    #if ENABLE_XKC_SENSOR && defined(ARDUINO_ARCH_ESP32)

        if (mqttReady) {
            if (!publishWaterSupplyState(waterSupplyAvailable)) {
                Serial.println("[SYSTEM] Water supply publishing failed");
            }
        }

    #endif

    // --------------------------------------
    // 11. Allow network writes to complete
    // --------------------------------------

    if (mqttReady) {
        delay(1500);
        disconnectMQTT();
    }

    if (wifiReady) {
        disconnectWiFi();
    }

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

    // Initialize RGB LED
    initializeRGB();

    // Initialize device identity
    if (!initializeDeviceIdentity()) {
        setRGBStatus(SystemStatus::ERROR);
        Serial.println("[SYSTEM] Device identity initialization failed");
        delay(1500);
        return;
    }

    // Device identity is mandatory for the remaining initialization.
    systemInitialized = true;

    // Initialize power manager
    initializePowerManager();

    // Initialize AJ-SR04M
    initializeSensor();

    // Initialize optional XKC-Y26S-V inlet supply sensor
    #if ENABLE_XKC_SENSOR && defined(ARDUINO_ARCH_ESP32)
        initializeXKCSensor();
    #endif

    // Initialize MQTT
    initializeMQTT();

    Serial.println("[SYSTEM] Initialization completed");
}

// ==========================================
// Main loop
// ==========================================

void loop() {

    // Skip measurement cycle if system is not initialized
    if (!systemInitialized) {
        Serial.println("[SYSTEM] System not initialized, skipping measurement cycle");
        delay(1000);
        return;
    }

    // Run the measurement cycle
    runMeasurementCycle();

    // Turn off RGB LED
    turnRGBOff();

    Serial.println("[SYSTEM] Entering deep sleep");

    // Enter deep sleep
    enterDeepSleep();
}
