
#include "water_calculator.h"
#include "config.h"

#include <cmath>

TankConfig getDefaultTankConfig() {
    return {
        0,          // configVersion: not yet configured
        "",         // tankId
        "",         // tankName
        "pending",  // registrationStatus
        0.0f,       // tankAreaCm2: supplied by Home Assistant
        DISTANCE_FULL_CM,
        DISTANCE_EMPTY_CM,
        WATER_WARNING_THRESHOLD_PERCENT,
        60
    };
}

WaterLevel calculateWaterLevel(
    float distanceCm,
    const TankConfig &config
) {
    WaterLevel result = {};

    result.distanceCm = distanceCm;
    result.valid = false;

    // Validate sensor reading and configuration.
    if (!std::isfinite(distanceCm) ||
        !std::isfinite(config.tankAreaCm2) ||
        !std::isfinite(config.fullDistanceCm) ||
        !std::isfinite(config.emptyDistanceCm) ||
        config.tankAreaCm2 <= 0.0f ||
        config.fullDistanceCm < 0.0f ||
        config.emptyDistanceCm <= config.fullDistanceCm ||
        distanceCm < config.fullDistanceCm ||
        distanceCm > config.emptyDistanceCm) {
        return result;
    }

    // Calculate usable water depth.
    const float usableDepth =
        config.emptyDistanceCm - config.fullDistanceCm;

    // Calculate water level fraction.
    float level =
        (config.emptyDistanceCm - distanceCm) / usableDepth;

    level = constrain(level, 0.0f, 1.0f);

    // Calculate percentage.
    result.levelPercent = level * 100.0f;

    // Calculate volume in litres.
    const float volumeCm3 =
        config.tankAreaCm2 * usableDepth * level;

    result.volumeLitres = volumeCm3 / 1000.0f;

    result.valid = true;

    return result;
}
