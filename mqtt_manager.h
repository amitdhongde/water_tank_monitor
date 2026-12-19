
#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>
#include "water_calculator.h"

// Initialize MQTT client
void initializeMQTT();

// Connect to MQTT broker
bool connectMQTT();

// Publish Home Assistant discovery configurations
bool publishHomeAssistantDiscovery();

// Publish water tank measurements
bool publishWaterTankState(const WaterLevel &waterLevel);

// Publish this device's registration announcement to Home Assistant.
bool publishDeviceRegistration();

// Set the currently active tank configuration.
void setActiveTankConfig(const TankConfig &config);

// Process incoming MQTT messages for a specified duration.
bool processMQTTMessages(uint32_t timeoutMs);

// Get the currently active tank configuration.
const TankConfig& getActiveTankConfig();

// Check whether a valid tank configuration is available.
bool isTankConfigLoaded();

// Disconnect MQTT
void disconnectMQTT();

// Check MQTT connection
bool isMQTTConnected();

#endif
