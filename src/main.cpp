#include <Arduino.h>
#include <M5Unified.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_idf_version.h>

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

// --- ESP-NOW Settings ---
typedef struct esp_now_message {
    int command; // e.g., 1 to trigger the action
} esp_now_message;

esp_now_message incomingData;
volatile bool actionPending = false;

// callback function that will be executed when data is received
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
void OnDataReceived(const esp_now_recv_info_t *info, const uint8_t *data, int data_len) {
    const uint8_t *mac_addr = info->src_addr;
#else
void OnDataReceived(const uint8_t *mac_addr, const uint8_t *data, int data_len) {
#endif
    if (data_len == sizeof(esp_now_message)) {
        memcpy(&incomingData, data, sizeof(incomingData));
        Serial.printf("ESP-NOW received command: %d from MAC: %02X:%02X:%02X:%02X:%02X:%02X\n", 
                      incomingData.command, mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
        
        // Trigger action based on command
        if (incomingData.command == 1) {
            actionPending = true;
        }
    } else {
        Serial.println("ESP-NOW: Received data size mismatch.");
    }
}
// ------------------------

void setup() {
    auto cfg = M5.config();
    cfg.external_spk = true;
    M5.begin(cfg);

    // Initialize subsystems
    ledManager.setup();      // Start Green
    wifiManager.setup();     // Blocking connect
    ledManager.setColor(CRGB::Black); // Turn off after connect

    // Init ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
    } else {
        Serial.println("ESP-NOW Initialized");
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        esp_now_register_recv_cb(OnDataReceived);
#else
        esp_now_register_recv_cb((esp_now_recv_cb_t)OnDataReceived);
#endif
    }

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

    if (M5.BtnA.wasPressed() || actionPending) {
        actionPending = false;
        performBtnAAction();
    }
    
    delay(1);
}
