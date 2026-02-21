#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <SPIFFS.h>
#include "AudioFileSourceSPIFFS.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputM5Speaker.h"
#include <vector>

enum class PlaybackMode {
    RANDOM,
    SINGLE
};

class AudioManager {
public:
    AudioManager();
    void setup();
    void loop();
    void play();
    void playRandomMP3();
    void playMP3(const String& filename);
    void setPlaybackMode(PlaybackMode mode);
    void setSingleFile(const String& filename);
    void stop();
    bool isRunning();
    void setOnPlaybackEnded(std::function<void()> callback);

private:
    void playFile(const String& path);
    AudioGeneratorMP3 *mp3;
    AudioFileSourceSPIFFS *fileFS;
    AudioOutputM5Speaker *out;
    static constexpr uint8_t m5spk_virtual_channel = 0;
    std::function<void()> onPlaybackEnded;
    PlaybackMode mode = PlaybackMode::RANDOM;
    String singleFileName;
};
