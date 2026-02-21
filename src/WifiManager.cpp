#include "WifiManager.h"

void WifiManager::setup() {
    Serial.println("Connecting to WiFi");
    WiFi.disconnect();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
  
    // Apply Static IP
    if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
        Serial.println("STA Failed to configure");
    }
  
    WiFi.begin(SSID, PASSWORD);

    // Note: M5.update() is usually called in the main loop or before this, 
    // but pure WiFi connection doesn't strictly depend on it unless we want to check buttons during connection.
    // The original code had M5.update() inside setup() before the while loop? No, it was just M5.update() call.
    // We will use a simple delay loop here.

    while (WiFi.status() != WL_CONNECTED) {
        Serial.println("...Connecting to WiFi");
        delay(1000);   
    }
    Serial.println("Connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
}
