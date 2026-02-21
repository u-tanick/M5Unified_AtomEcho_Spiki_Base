#pragma once
#include <Arduino.h>
#include <WebServer.h>

class WebServerManager {
public:
    WebServerManager();
    void setup();
    void loop();
    void setBtnACallback(std::function<void()> callback);
    void setAudioModeCallback(std::function<void(const String&, const String&)> callback);

private:
    WebServer server;
    std::function<void()> onBtnAPressed;
    std::function<void(const String&, const String&)> onAudioModeChanged;

    void handleRoot();
    void handleBtnA();
    void handleSetAudioMode();

    static const char INDEX_HTML[];
};
