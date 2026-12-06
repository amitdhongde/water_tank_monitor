
#ifndef WATER_CALCULATOR_H
#define WATER_CALCULATOR_H

struct WaterLevel {
    float distanceCm;
    float levelPercent;
    float volumeLitres;
    bool valid;
};

WaterLevel calculateWaterLevel(float distanceCm);

#endif
