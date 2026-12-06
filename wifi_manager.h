
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

// Connect to configured Wi-Fi network.
// Returns true if connected successfully.
bool connectWiFi();

// Disconnect from Wi-Fi.
void disconnectWiFi();

// Check Wi-Fi connection status.
bool isWiFiConnected();

#endif
