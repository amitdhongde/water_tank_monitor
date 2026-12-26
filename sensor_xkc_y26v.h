
#ifndef SENSOR_XKC_Y26V_H
#define SENSOR_XKC_Y26V_H

#include "config.h"
#include <Arduino.h>

// Initialise the XKC-Y26S-V digital input.
// This function is available only when the sensor
// is enabled on an ESP32 platform.
#if ENABLE_XKC_SENSOR && defined(ARDUINO_ARCH_ESP32)

void initializeXKCSensor();

// Read the inlet supply detection state.
//
// Returns:
//   true  - Liquid detected at the sensor position.
//   false - Liquid not detected at the sensor position.
bool readXKCSupplyAvailable();

#endif

#endif
