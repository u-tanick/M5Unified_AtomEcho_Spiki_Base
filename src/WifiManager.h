#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "Config.h"

class WifiManager {
public:
    void setup();

private:
    const char *SSID = "Buffalo-UK-24";
    const char *PASSWORD = "catWalk59@bflo24";

    // Static IP Configuration
    IPAddress local_IP{WIFI_LOCAL_IP};
    IPAddress gateway{WIFI_GATEWAY};
    IPAddress subnet{WIFI_SUBNET};
    IPAddress primaryDNS{WIFI_PRIMARY_DNS};
    IPAddress secondaryDNS{WIFI_SECONDARY_DNS};
};
