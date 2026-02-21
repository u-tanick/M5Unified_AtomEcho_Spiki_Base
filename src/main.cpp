#include <Arduino.h>
#include <M5Unified.h>

#include "Config.h"
#include "WifiManager.h"
#include "WebServerManager.h"
#include "AudioManager.h"
#ifdef USE_SERVO
#include "ServoManager.h"
#endif
#include "LedManager.h"

WifiManager wifiManager;
WebServerManager webServerManager;
AudioManager audioManager;
#ifdef USE_SERVO
ServoManager servoManager;
#endif
LedManager ledManager;

void performBtnAAction() {
    M5.Speaker.tone(1000, 100);
    ledManager.startRainbow();
#ifdef USE_SERVO
    servoManager.startMotion();
#endif
    audioManager.play();
}

void setup() {
    auto cfg = M5.config();
    cfg.external_spk = true;
    M5.begin(cfg);

    // Initialize subsystems
    ledManager.setup();      // Start Green
    wifiManager.setup();     // Blocking connect
    ledManager.setColor(CRGB::Black); // Turn off after connect

#ifdef USE_SERVO
    servoManager.setup();
#endif
    audioManager.setup();
    webServerManager.setup();

    // Set callbacks
    webServerManager.setBtnACallback(performBtnAAction);

    webServerManager.setAudioModeCallback([](const String& mode, const String& file) {
        if (mode == "random") {
            audioManager.setPlaybackMode(PlaybackMode::RANDOM);
            Serial.println("Audio mode: RANDOM");
        } else if (mode == "single") {
            audioManager.setPlaybackMode(PlaybackMode::SINGLE);
            if (file.length() > 0) {
                audioManager.setSingleFile(file);
                Serial.printf("Audio mode: SINGLE, file: %s\n", file.c_str());
            } else {
                Serial.println("Audio mode: SINGLE, but no file specified.");
            }
        }
    });
    
    audioManager.setOnPlaybackEnded([]() {
        ledManager.stopRainbow();
    });
}

void loop() {
    M5.update();
    
    webServerManager.loop();
#ifdef USE_SERVO
    servoManager.loop();
#endif
    ledManager.loop();
    audioManager.loop();

    if (M5.BtnA.wasPressed()) {
        performBtnAAction();
    }
    
    delay(1);
}
