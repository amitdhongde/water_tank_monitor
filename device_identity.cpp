
#include "device_identity.h"

#if defined(ESP8266)
    #include <ESP8266WiFi.h>
#elif defined(ARDUINO_ARCH_ESP32)
    #include <esp_mac.h>
#else
    #error "Unsupported board architecture"
#endif

static String deviceMacAddress;
static String deviceHardwareId;

bool initializeDeviceIdentity() {

    uint8_t mac[6];

#if defined(ESP8266)

    WiFi.macAddress(mac);

#elif defined(ARDUINO_ARCH_ESP32)

    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        Serial.println("[IDENTITY] Failed to read factory MAC");
        return false;
    }

#endif

    char macBuffer[18];

    snprintf(
        macBuffer,
        sizeof(macBuffer),
        "%02X:%02X:%02X:%02X:%02X:%02X",
        mac[0], mac[1], mac[2],
        mac[3], mac[4], mac[5]
    );

    deviceMacAddress = String(macBuffer);

    // Hardware ID: uppercase MAC without separators.
    deviceHardwareId = deviceMacAddress;
    deviceHardwareId.replace(":", "");

    Serial.println("[IDENTITY] Device identity initialized");
    Serial.printf("[IDENTITY] MAC Address: %s\n",
                  deviceMacAddress.c_str());
    Serial.printf("[IDENTITY] Hardware ID: %s\n",
                  deviceHardwareId.c_str());

    return true;
}

String getDeviceMacAddress() {
    return deviceMacAddress;
}

String getDeviceHardwareId() {
    return deviceHardwareId;
}
