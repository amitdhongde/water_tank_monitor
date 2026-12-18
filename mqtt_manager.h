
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

// Disconnect MQTT
void disconnectMQTT();

// Check MQTT connection
bool isMQTTConnected();

#endif
