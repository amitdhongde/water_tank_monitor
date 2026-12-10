
#ifndef RGB_STATUS_H
#define RGB_STATUS_H

#include <Arduino.h>

enum class SystemStatus {
    OFF,
    MEASURING,
    WIFI_CONNECTING,
    MQTT_CONNECTING,
    HEALTHY,
    WATER_WARNING,
    ERROR
};

void initializeRGB();
void setRGBStatus(SystemStatus status);
void turnRGBOff();

#endif
