
#include "water_calculator.h"
#include "config.h"

#include <math.h>
#include <cmath>

WaterLevel calculateWaterLevel(float distanceCm) {

    WaterLevel result = {};

    result.distanceCm = distanceCm;
    result.valid = false;

    // Reject impossible or out-of-calibration readings
    if (!std::isfinite(distanceCm) ||
        distanceCm < DISTANCE_FULL_CM ||
        distanceCm > DISTANCE_EMPTY_CM) {
        return result;
    }

    float level =
        (DISTANCE_EMPTY_CM - distanceCm) /
        USABLE_WATER_DEPTH_CM;

    // Clamp percentage
    level = constrain(level, 0.0f, 1.0f);

    result.levelPercent = level * 100.0f;

    result.volumeLitres =
        TANK_CAPACITY_LITRES * level;

    result.valid = true;

    return result;
}
