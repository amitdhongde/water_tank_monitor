
#ifndef TANK_CONFIG_STORE_H
#define TANK_CONFIG_STORE_H

#include "water_calculator.h"

// Load configuration from ESP32 NVS.
// Returns true if a valid saved configuration exists.
// Otherwise loads firmware defaults and returns false.
bool loadTankConfig(TankConfig &config);

// Validate and save configuration to ESP32 NVS.
bool saveTankConfig(const TankConfig &config);

// Clear saved configuration from NVS.
void resetTankConfig();

#endif
