#pragma once
#include <Arduino.h>
#include <WiFi.h>

class WifiManager {
public:
    void setup();

private:
    const char *SSID = "Buffalo-UK-24";
    const char *PASSWORD = "catWalk59@bflo24";

    // Static IP Configuration
    IPAddress local_IP{192, 168, 11, 50};
    IPAddress gateway{192, 168, 11, 1};
    IPAddress subnet{255, 255, 255, 0};
    IPAddress primaryDNS{8, 8, 8, 8};
    IPAddress secondaryDNS{8, 8, 4, 4};
};
