
#include "rgb_status.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel rgbLED(
    RGB_LED_COUNT,
    RGB_LED_PIN,
    NEO_GRB + NEO_KHZ800
);

void initializeRGB() {
    rgbLED.begin();
    rgbLED.setBrightness(RGB_LED_BRIGHTNESS);
    rgbLED.clear();
    rgbLED.show();

    Serial.println("[RGB] Initialized");
}

void setRGBStatus(SystemStatus status) {

    uint32_t color;

    switch (status) {

        case SystemStatus::HEALTHY:
            color = rgbLED.Color(0, 255, 0);       // Green
            break;

        case SystemStatus::WIFI_CONNECTING:
            color = rgbLED.Color(0, 0, 255);       // Blue
            break;

        case SystemStatus::MQTT_CONNECTING:
            color = rgbLED.Color(128, 0, 128);     // Purple
            break;

        case SystemStatus::MEASURING:
            color = rgbLED.Color(255, 255, 0);     // Yellow
            break;

        case SystemStatus::ERROR:
            color = rgbLED.Color(255, 0, 0);       // Red
            break;

        case SystemStatus::WATER_WARNING:
            color = rgbLED.Color(255, 80, 0);      // Orange
            break;

        case SystemStatus::OFF:
        default:
            turnRGBOff();
            return;
    }

    rgbLED.setPixelColor(0, color);
    rgbLED.show();
}

void turnRGBOff() {
    rgbLED.clear();
    rgbLED.show();
}
