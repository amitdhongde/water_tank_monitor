
#ifndef WATER_CALCULATOR_H
#define WATER_CALCULATOR_H

#include <Arduino.h>


struct TankConfig {
    uint32_t configVersion;

    char tankId[64];
    char tankName[96];
    char registrationStatus[16];

    float tankAreaCm2;
    float fullDistanceCm;
    float emptyDistanceCm;
    float warningThresholdPercent;
    uint32_t measurementIntervalSeconds;
};

struct WaterLevel {
    float distanceCm;
    float levelPercent;
    float volumeLitres;
    bool valid;
};

// Return firmware defaults.
// Tank area remains zero until configured through Home Assistant.
TankConfig getDefaultTankConfig();

// Calculate water level using runtime configuration.
WaterLevel calculateWaterLevel(
    float distanceCm,
    const TankConfig &config
);

#endif
