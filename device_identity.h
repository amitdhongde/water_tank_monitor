
#ifndef DEVICE_IDENTITY_H
#define DEVICE_IDENTITY_H

#include <Arduino.h>

bool initializeDeviceIdentity();
String getDeviceMacAddress();
String getDeviceHardwareId();

#endif
