
#ifndef SENSOR_AJ_SR04M_H
#define SENSOR_AJ_SR04M_H

#include <Arduino.h>

// Initialize AJ-SR04M Trigger/Echo pins
void initializeSensor();

// Take three readings and return the median distance.
// Returns false if insufficient valid readings are obtained.
bool readDistanceCm(float &distanceCm);

#endif
