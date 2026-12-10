#include "wifi_manager.h"
#include "arduino_secrets.h"

// Shared implementation for ESP8266 and ESP32
#if defined(ESP8266)
    #include <ESP8266WiFi.h>
#elif defined(ARDUINO_ARCH_ESP32)
    #include <WiFi.h>
#else
    #error "Unsupported board architecture"
#endif

bool connectWiFi() {

    Serial.println("[WiFi] Connecting...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(
        SECRET_WIFI_SSID,
        SECRET_WIFI_PASSWORD
    );

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED) {

        if (millis() - startTime >= SECRET_WIFI_TIMEOUT) {

            Serial.println("[WiFi] Connection timeout");

            WiFi.disconnect(true);
            return false;
        }

        Serial.print(".");
        delay(500);
    }

    Serial.println();
    Serial.println("[WiFi] Connected!");

    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());

    Serial.print("[WiFi] Signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    return true;
}

void disconnectWiFi() {

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    Serial.println("[WiFi] Disconnected");
}

bool isWiFiConnected() {

    return WiFi.status() == WL_CONNECTED;
}
