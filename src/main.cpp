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
    Serial.println("Action Triggered");
    M5.Speaker.tone(1000, 100);
    delay(150); // Wait for tone to finish to prevent I2S conflict with MP3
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

    webServerManager.setAudioModeCallback([](const String& mode, const String& files_str) {
        if (mode == "random_all") {
            audioManager.setPlaybackMode(PlaybackMode::RANDOM_ALL);
            Serial.println("Audio mode: RANDOM_ALL");
        } else if (mode == "random_specified") {
            audioManager.setPlaybackMode(PlaybackMode::RANDOM_SPECIFIED);
            if (files_str.length() > 0) {
                std::vector<String> fileList;
                int start = 0;
                int end = files_str.indexOf(',');
                while (end != -1) {
                    String f = files_str.substring(start, end);
                    f.trim();
                    if (f.length() > 0) fileList.push_back(f);
                    start = end + 1;
                    end = files_str.indexOf(',', start);
                }
                String f = files_str.substring(start);
                f.trim();
                if (f.length() > 0) fileList.push_back(f);
                
                audioManager.setSpecifiedFiles(fileList);
                Serial.printf("Audio mode: RANDOM_SPECIFIED, files: %s\n", files_str.c_str());
            } else {
                Serial.println("Audio mode: RANDOM_SPECIFIED, but no files specified.");
            }
        }
    });
    
    audioManager.setOnPlaybackEnded([]() {
        Serial.println("Audio playback ended.");
#ifndef USE_SERVO
        ledManager.stopRainbow();
#endif
    });

#ifdef USE_SERVO
    servoManager.setOnMotionEnded([]() {
        Serial.println("Servo motion ended.");
        ledManager.stopRainbow();
    });
#endif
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
