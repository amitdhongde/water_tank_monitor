
#include "mqtt_manager.h"
#include "config.h"
#include "tank_config_store.h"
#include "arduino_secrets.h"
#include "device_identity.h"
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <cmath>

// Shared implementation for ESP8266 and ESP32
#if defined(ESP8266)
    #include <ESP8266WiFi.h>
#elif defined(ARDUINO_ARCH_ESP32)
    #include <WiFi.h>
#else
    #error "Unsupported board architecture"
#endif

static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);

// Active configuration for this measurement cycle.
static TankConfig activeTankConfig = getDefaultTankConfig();

static bool activeConfigLoaded = false;
static bool configMessageReceived = false;

static void mqttMessageCallback(
    char* topic,
    byte* payload,
    unsigned int length
) {
    Serial.print("[MQTT] Message received: ");
    Serial.println(topic);

    DynamicJsonDocument doc(512);

    DeserializationError error =
        deserializeJson(doc, payload, length);

    if (error) {
        Serial.print("[CONFIG] JSON parsing failed: ");
        Serial.println(error.c_str());
        return;
    }

    if (doc["schema_version"] != 1 ||
        !doc.containsKey("config_version") ||
        !doc.containsKey("tank_area_cm2") ||
        !doc.containsKey("full_distance_cm") ||
        !doc.containsKey("empty_distance_cm") ||
        !doc.containsKey("warning_threshold_percent") ||
        !doc.containsKey("measurement_interval_seconds")) {

        Serial.println("[CONFIG] Invalid configuration payload");
        return;
    }

    uint32_t incomingVersion =
        doc["config_version"].as<uint32_t>();

    if (incomingVersion == 0) {
        Serial.println("[CONFIG] Invalid configuration version");
        return;
    }

    TankConfig newConfig;
    newConfig.configVersion = incomingVersion;

    newConfig.tankAreaCm2 =
        doc["tank_area_cm2"].as<float>();

    newConfig.fullDistanceCm =
        doc["full_distance_cm"].as<float>();

    newConfig.emptyDistanceCm =
        doc["empty_distance_cm"].as<float>();

    newConfig.warningThresholdPercent =
        doc["warning_threshold_percent"].as<float>();

    newConfig.measurementIntervalSeconds =
        doc["measurement_interval_seconds"].as<uint32_t>();

    Serial.printf(
        "[CONFIG] Stored version: %lu, Incoming version: %lu\n",
        (unsigned long)activeTankConfig.configVersion,
        (unsigned long)incomingVersion
    );

    // Check if the incoming configuration is newer than the active one.
    if (activeConfigLoaded) {

        if (incomingVersion == activeTankConfig.configVersion) {
            Serial.println("[CONFIG] Configuration already up to date");
            configMessageReceived = true;
            return;
        }

        if (incomingVersion < activeTankConfig.configVersion) {
            Serial.println("[CONFIG] Older configuration rejected");
            configMessageReceived = true;
            return;
        }
    }

    // Save the new configuration to NVS.
    if (!saveTankConfig(newConfig)) {
        Serial.println("[CONFIG] Configuration rejected");
        return;
    }

    activeTankConfig = newConfig;
    activeConfigLoaded = true;
    configMessageReceived = true;

    Serial.println("[CONFIG] Configuration applied");

    Serial.printf(
        "[CONFIG] Area: %.2f cm2\n",
        activeTankConfig.tankAreaCm2
    );

    Serial.printf(
        "[CONFIG] Full distance: %.2f cm\n",
        activeTankConfig.fullDistanceCm
    );

    Serial.printf(
        "[CONFIG] Empty distance: %.2f cm\n",
        activeTankConfig.emptyDistanceCm
    );

    Serial.printf(
        "[CONFIG] Warning threshold: %.2f %%\n",
        activeTankConfig.warningThresholdPercent
    );

    Serial.printf(
        "[CONFIG] Measurement interval: %lu seconds\n",
        (unsigned long)activeTankConfig.measurementIntervalSeconds
    );
}

// ------------------------------------------
// Initialize MQTT
// ------------------------------------------

void initializeMQTT() {

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    mqttClient.setCallback(mqttMessageCallback);

    Serial.println("[MQTT] Initialized");
}

// ------------------------------------------
// Connect to MQTT broker
// ------------------------------------------

bool connectMQTT() {

    if (mqttClient.connected()) {
        return true;
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[MQTT] WiFi is not connected");
        return false;
    }

    Serial.println("[MQTT] Connecting...");

    bool connected = mqttClient.connect(
        MQTT_CLIENT_ID,
        SECRET_MQTT_USERNAME,
        SECRET_MQTT_PASSWORD
    );

    if (!connected) {
        Serial.print("[MQTT] Connection failed. State: ");
        Serial.println(mqttClient.state());
        return false;
    }

    Serial.println("[MQTT] Connected!");

    String configTopic =
        "water_tank/devices/" +
        getDeviceHardwareId() +
        "/config";

    if (mqttClient.subscribe(configTopic.c_str(), 0)) {
        Serial.print("[MQTT] Subscribed to: ");
        Serial.println(configTopic);
    } else {
        Serial.println("[MQTT] Configuration subscription failed");
    }

    return true;
}

// ------------------------------------------
// Publish device registration announcement
// ------------------------------------------

bool publishDeviceRegistration() {

    // Registration requires an active MQTT connection.
    if (!mqttClient.connected()) {
        Serial.println("[MQTT] Cannot register device: not connected");
        return false;
    }

    // Make sure the hardware identity is available.
    String uniqueId = getDeviceHardwareId();
    String macAddress = getDeviceMacAddress();

    if (uniqueId.length() == 0 || macAddress.length() == 0) {
        Serial.println("[MQTT] Device identity is unavailable");
        return false;
    }

    // Registration topic shared by all water tank monitors.
    const char* registrationTopic = MQTT_REGISTRATION_TOPIC;

    // Identify the hardware platform at compile time.
#if defined(ESP8266)
    const char* deviceModel = "ESP8266";
#elif defined(ARDUINO_ARCH_ESP32)
    const char* deviceModel = "ESP32-C6";
#else
    const char* deviceModel = "Unknown";
#endif

    // Firmware version for device identification.
    // Update this value when releasing a new firmware version.
    const char* firmwareVersion = "1.0.0";

    // Build the registration payload.
    char payload[300];

    snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"unique_id\":\"%s\","
            "\"mac_address\":\"%s\","
            "\"model\":\"%s\","
            "\"firmware_version\":\"%s\","
            "\"status\":\"registration_pending\""
        "}",
        uniqueId.c_str(),
        macAddress.c_str(),
        deviceModel,
        firmwareVersion
    );

    // Publish the registration announcement.
    // PubSubClient publishes at QoS 0.
    // We will retry on a subsequent device wake-up if needed.
    bool published = mqttClient.publish(
        registrationTopic,
        payload
    );

    if (published) {
        Serial.println("[MQTT] Device registration announcement published");
        Serial.print("[MQTT] Registration payload: ");
        Serial.println(payload);
    } else {
        Serial.println("[MQTT] Device registration announcement failed");
    }

    return published;
}

// ------------------------------------------
// Home Assistant discovery
// ------------------------------------------

bool publishHomeAssistantDiscovery() {

    if (!mqttClient.connected()) {
        return false;
    }

    char deviceInfo[200];

    snprintf(
        deviceInfo,
        sizeof(deviceInfo),
        "\"device\":{"
            "\"identifiers\":[\"%s\"],"
            "\"name\":\"Water Tank Monitor\","
            "\"manufacturer\":\"DIY\","
            "\"model\":\"ESP8266 / ESP32 AJ-SR04M\""
        "}",
        MQTT_DEVICE_ID
    );

    char payload[700];

    // Water level discovery
    snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"name\":\"Water Tank Level\","
            "\"unique_id\":\"water_tank_level\","
            "\"state_topic\":\"%s\","
            "\"value_template\":\"{{ value_json.level_percent }}\","
            "\"unit_of_measurement\":\"%%\","
            "\"state_class\":\"measurement\","
            "\"icon\":\"mdi:water-percent\","
            "%s"
        "}",
        MQTT_STATE_TOPIC,
        deviceInfo
    );

    if (!mqttClient.publish(
        "homeassistant/sensor/water_tank/level/config",
        payload,
        true
    )) {
        Serial.println("[MQTT] Level discovery publish failed");
        return false;
    }

    // Water volume discovery
    snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"name\":\"Water Tank Volume\","
            "\"unique_id\":\"water_tank_volume\","
            "\"state_topic\":\"%s\","
            "\"value_template\":\"{{ value_json.volume_litres }}\","
            "\"unit_of_measurement\":\"L\","
            "\"state_class\":\"measurement\","
            "\"icon\":\"mdi:water\","
            "%s"
        "}",
        MQTT_STATE_TOPIC,
        deviceInfo
    );

    if (!mqttClient.publish(
        "homeassistant/sensor/water_tank/volume/config",
        payload,
        true
    )) {
        Serial.println("[MQTT] Volume discovery publish failed");
        return false;
    }

    // Sensor distance discovery
    snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"name\":\"Water Tank Distance\","
            "\"unique_id\":\"water_tank_distance\","
            "\"state_topic\":\"%s\","
            "\"value_template\":\"{{ value_json.distance_cm }}\","
            "\"unit_of_measurement\":\"cm\","
            "\"device_class\":\"distance\","
            "\"state_class\":\"measurement\","
            "\"icon\":\"mdi:ruler\","
            "%s"
        "}",
        MQTT_STATE_TOPIC,
        deviceInfo
    );

    if (!mqttClient.publish(
        "homeassistant/sensor/water_tank/distance/config",
        payload,
        true
    )) {
        Serial.println("[MQTT] Distance discovery publish failed");
        return false;
    }

    Serial.println("[MQTT] Home Assistant discovery published");

    return true;
}

// ------------------------------------------
// Publish water tank state
// ------------------------------------------

bool publishWaterTankState(const WaterLevel &waterLevel) {

    if (!mqttClient.connected()) {
        Serial.println("[MQTT] Not connected");
        return false;
    }

    if (!waterLevel.valid) {
        Serial.println("[MQTT] Invalid water level; not publishing");
        return false;
    }

    char payload[200];

    snprintf(
        payload,
        sizeof(payload),
        "{"
            "\"distance_cm\":%.2f,"
            "\"level_percent\":%.2f,"
            "\"volume_litres\":%.2f"
        "}",
        waterLevel.distanceCm,
        waterLevel.levelPercent,
        waterLevel.volumeLitres
    );

    bool published = mqttClient.publish(
        MQTT_STATE_TOPIC,
        payload,
        true
    );

    if (published) {
        Serial.print("[MQTT] Published: ");
        Serial.println(payload);
    } else {
        Serial.println("[MQTT] State publish failed");
    }

    return published;
}

// ------------------------------------------
// Disconnect MQTT
// ------------------------------------------

void disconnectMQTT() {

    if (mqttClient.connected()) {
        mqttClient.disconnect();
    }

    Serial.println("[MQTT] Disconnected");
}

// ------------------------------------------
// Connection status
// ------------------------------------------

bool isMQTTConnected() {
    return mqttClient.connected();
}

void setActiveTankConfig(const TankConfig &config) {
    activeTankConfig = config;
    activeConfigLoaded = config.tankAreaCm2 > 0.0f;
}

const TankConfig& getActiveTankConfig() {
    return activeTankConfig;
}

bool isTankConfigLoaded() {
    return activeConfigLoaded;
}

bool processMQTTMessages(uint32_t timeoutMs) {
    if (!mqttClient.connected()) {
        return false;
    }

    configMessageReceived = false;

    unsigned long startTime = millis();

    while (!configMessageReceived &&
           millis() - startTime < timeoutMs) {

        mqttClient.loop();
        delay(10);
    }

    return configMessageReceived;
}
