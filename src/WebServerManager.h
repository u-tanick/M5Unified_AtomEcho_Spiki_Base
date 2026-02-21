#pragma once
#include <Arduino.h>
#include <WebServer.h>

class WebServerManager {
public:
    WebServerManager();
    void setup();
    void loop();
    void setBtnACallback(std::function<void()> callback);

private:
    WebServer server;
    std::function<void()> onBtnAPressed;

    void handleRoot();
    void handleBtnA();

    static const char INDEX_HTML[];
};
