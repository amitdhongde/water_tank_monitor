
#include "tank_config_store.h"

#include <Preferences.h>
#include <cmath>

static const char* NVS_NAMESPACE = "tank_config";

static bool isValidConfig(const TankConfig &config) {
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

    // Mark incomplete while updating the individual values.
    preferences.putBool("configured", false);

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
