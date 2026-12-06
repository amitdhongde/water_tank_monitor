
#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <Arduino.h>

// Initialize power management GPIO
void initializePowerManager();

// Switch ultrasonic sensor power ON/OFF
void sensorPowerOn();
void sensorPowerOff();

// Enter configured deep sleep
void enterDeepSleep();

#endif
