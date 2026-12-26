
#include "tank_config_store.h"

#include <Preferences.h>
#include <cmath>
#include <cstring>

static const char* NVS_NAMESPACE = "tank_config";

static bool isValidConfig(const TankConfig &config) {

    // Ensure fixed-size character arrays are null-terminated.
    if (memchr(config.tankId, '\0', sizeof(config.tankId)) == nullptr ||
        memchr(config.tankName, '\0', sizeof(config.tankName)) == nullptr ||
        memchr(config.registrationStatus, '\0',
               sizeof(config.registrationStatus)) == nullptr) {
        return false;
    }

    // Validate mandatory configuration identity.
    if (config.configVersion == 0 ||
        strlen(config.tankId) == 0 ||
        strlen(config.tankName) == 0) {
        return false;
    }

    // Validate registration lifecycle state.
    if (strcmp(config.registrationStatus, "pending") != 0 &&
        strcmp(config.registrationStatus, "registered") != 0 &&
        strcmp(config.registrationStatus, "disabled") != 0) {
        return false;
    }

    // Validate numeric configuration values.
    return
        std::isfinite(config.tankAreaCm2) &&
        std::isfinite(config.fullDistanceCm) &&
        std::isfinite(config.emptyDistanceCm) &&
        std::isfinite(config.warningThresholdPercent) &&

        config.tankAreaCm2 > 0.0f &&
        config.fullDistanceCm >= 0.0f &&
        config.emptyDistanceCm > config.fullDistanceCm &&
        config.warningThresholdPercent >= 0.0f &&
        config.warningThresholdPercent <= 100.0f &&

        config.measurementIntervalSeconds >= 10 &&
        config.measurementIntervalSeconds <= 86400;
}

bool loadTankConfig(TankConfig &config) {
    Preferences preferences;

    config = getDefaultTankConfig();

    if (!preferences.begin(NVS_NAMESPACE, true)) {
        Serial.println("[CONFIG] NVS read failed");
        return false;
    }

    bool configured = preferences.getBool("configured", false);

    if (!configured) {
        preferences.end();
        Serial.println("[CONFIG] No saved configuration found");
        return false;
    }
    
    config.configVersion =
        preferences.getUInt("config_version", 0);

    // Load registration status from NVS.
    String registrationStatus =
        preferences.getString("reg_status", "pending");

    strlcpy(
        config.registrationStatus,
        registrationStatus.c_str(),
        sizeof(config.registrationStatus)
    );

    config.tankAreaCm2 =
        preferences.getFloat("area", 0.0f);

    config.fullDistanceCm =
        preferences.getFloat("full", 25.0f);

    config.emptyDistanceCm =
        preferences.getFloat("empty", 65.0f);

    config.warningThresholdPercent =
        preferences.getFloat("warning", 40.0f);

    config.measurementIntervalSeconds =
        preferences.getUInt("interval", 60);

    String storedTankId =
        preferences.getString("tank_id", "");

    String storedTankName =
        preferences.getString("tank_name", "");

    storedTankId.toCharArray(
        config.tankId,
        sizeof(config.tankId)
    );

    storedTankName.toCharArray(
        config.tankName,
        sizeof(config.tankName)
    );

    preferences.end();

    if (!isValidConfig(config)) {
        Serial.println("[CONFIG] Saved configuration is invalid");
        config = getDefaultTankConfig();
        return false;
    }

    Serial.println("[CONFIG] Configuration loaded from NVS");
    return true;
}

bool saveTankConfig(const TankConfig &config) {
    if (!isValidConfig(config)) {
        Serial.println("[CONFIG] Invalid configuration; not saving");
        return false;
    }

    Preferences preferences;

    if (!preferences.begin(NVS_NAMESPACE, false)) {
        Serial.println("[CONFIG] NVS write failed");
        return false;
    }

    // Mark configuration as incomplete before updating individual values.
    // If this write fails, do not proceed with the update.
    if (preferences.putBool("configured", false) == 0) {
        Serial.println("[CONFIG] Unable to mark configuration as incomplete");
        preferences.end();
        return false;
    }

    bool success = true;

    success &= preferences.putUInt(
        "config_version", config.configVersion) > 0;

    success &= preferences.putString(
        "reg_status", config.registrationStatus) > 0;

    success &= preferences.putFloat(
        "area", config.tankAreaCm2) > 0;

    success &= preferences.putFloat(
        "full", config.fullDistanceCm) > 0;

    success &= preferences.putFloat(
        "empty", config.emptyDistanceCm) > 0;

    success &= preferences.putFloat(
        "warning", config.warningThresholdPercent) > 0;

    success &= preferences.putUInt(
        "interval", config.measurementIntervalSeconds) > 0;

    success &= preferences.putString(
        "tank_id", String(config.tankId)) > 0;

    success &= preferences.putString(
        "tank_name", String(config.tankName)) > 0;

    // Mark complete only after all values are saved.
    if (success) {
        success = preferences.putBool("configured", true) > 0;
    }

    preferences.end();

    if (success) {
        Serial.println("[CONFIG] Configuration saved to NVS");
    } else {
        Serial.println("[CONFIG] Failed to save configuration");
    }

    return success;
}

void resetTankConfig() {
    Preferences preferences;

    if (!preferences.begin(NVS_NAMESPACE, false)) {
        Serial.println("[CONFIG] Unable to open NVS for reset");
        return;
    }

    preferences.clear();
    preferences.end();

    Serial.println("[CONFIG] Saved configuration cleared");
}
