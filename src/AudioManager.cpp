#include "AudioManager.h"

AudioManager::AudioManager() : mp3(nullptr), fileFS(nullptr), out(nullptr) {}

void AudioManager::setup() {
    { /// custom setting
        auto spk_cfg = M5.Speaker.config();
        /// Increasing the sample_rate will improve the sound quality instead of increasing the CPU load.
        spk_cfg.sample_rate = 96000; 
        spk_cfg.task_pinned_core = PRO_CPU_NUM; // Move to Core 0 to avoid conflict with FastLED/Main Loop
        M5.Speaker.config(spk_cfg);
    }
    M5.Speaker.begin();
    M5.Speaker.setVolume(200);

    SPIFFS.begin(true);

    out = new AudioOutputM5Speaker(&M5.Speaker, m5spk_virtual_channel);
    mp3 = new AudioGeneratorMP3();
}

void AudioManager::playRandomMP3() {
    std::vector<String> mp3Files;
    File dir = SPIFFS.open("/mp3");
    if (!dir || !dir.isDirectory()) {
        Serial.println("Failed to open /mp3 directory");
        return;
    }

    File file = dir.openNextFile();
    while (file) {
        String fileName = file.name();
        if (fileName.endsWith(".mp3")) {
            mp3Files.push_back(fileName);
        }
        file = dir.openNextFile();
    }

    if (mp3Files.empty()) {
        Serial.println("No MP3 files found in /mp3");
        return;
    }

    int randomIndex = random(mp3Files.size());
    String selectedFile = mp3Files[randomIndex];
    if (!selectedFile.startsWith("/")) {
        selectedFile = "/mp3/" + selectedFile;
    } else if (!selectedFile.startsWith("/mp3/")) {
        selectedFile = "/mp3" + selectedFile;
    }
  
    playFile(selectedFile);
}

void AudioManager::playMP3(const String& filename) {
    String path = filename;
    if (!path.startsWith("/")) {
        path = "/mp3/" + path;
    } else if (!path.startsWith("/mp3/")) {
        path = "/mp3" + path;
    }
    playFile(path);
}

void AudioManager::playFile(const String& path) {
    Serial.printf("Playing: %s\n", path.c_str());

    if (fileFS) {
        delete fileFS;
        fileFS = nullptr;
    }
    fileFS = new AudioFileSourceSPIFFS(path.c_str());
  
    // M5.Speaker must be active
    M5.Speaker.begin(); 
    if (mp3->isRunning()) mp3->stop();
    mp3->begin(fileFS, out);
}

void AudioManager::setPlaybackMode(PlaybackMode mode) {
    this->mode = mode;
}

void AudioManager::setSingleFile(const String& filename) {
    this->singleFileName = filename;
}

void AudioManager::play() {
    if (mode == PlaybackMode::RANDOM) {
        playRandomMP3();
    } else {
        if (singleFileName.length() > 0) {
            playMP3(singleFileName);
        } else {
            Serial.println("No single file selected");
        }
    }
}

void AudioManager::stop() {
    if (mp3->isRunning()) {
        mp3->stop();
    }
}

bool AudioManager::isRunning() {
    return mp3->isRunning();
}

void AudioManager::setOnPlaybackEnded(std::function<void()> callback) {
    onPlaybackEnded = callback;
}

void AudioManager::loop() {
    if (mp3 && mp3->isRunning()) {
        if (!mp3->loop()) {
            mp3->stop();
            Serial.println("mp3 stop");
            if (onPlaybackEnded) {
                onPlaybackEnded();
            }
        }
    }
}
