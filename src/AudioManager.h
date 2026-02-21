#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <SPIFFS.h>
#include "AudioFileSourceSPIFFS.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputM5Speaker.h"
#include <vector>

class AudioManager {
public:
    AudioManager();
    void setup();
    void loop();
    void playRandomMP3();
    void stop();
    bool isRunning();
    void setOnPlaybackEnded(std::function<void()> callback);

private:
    AudioGeneratorMP3 *mp3;
    AudioFileSourceSPIFFS *fileFS;
    AudioOutputM5Speaker *out;
    static constexpr uint8_t m5spk_virtual_channel = 0;
    std::function<void()> onPlaybackEnded;
};
