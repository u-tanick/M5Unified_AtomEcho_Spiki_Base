#pragma once

#include <Arduino.h>
#include <vector>

// Enable/Disable features
// Comment out the following lines to disable the respective feature

#define USE_SERVO
// #define USE_EXTERNAL_LED

// Playback Pattern Options
enum class PlaybackMode {
    RANDOM_ALL,
    RANDOM_SPECIFIED
};

// --- Audio Settings ---
// Default playback mode
// #define DEFAULT_PLAYBACK_MODE PlaybackMode::RANDOM_ALL
#define DEFAULT_PLAYBACK_MODE PlaybackMode::RANDOM_SPECIFIED

// Specified files for RANDOM_SPECIFIED mode
static const std::vector<String> DEFAULT_SPECIFIED_FILES = {
// // Spiki-Walk-Happy
//     "chuayo.mp3",
//     "murugorureziru.mp3",
//     "squash.mp3"
// Spiki-Walk-Cry
    "aau.mp3",
    "deruzibazeyo.mp3",
    "fullbazeyo.mp3",
    "notviolence.mp3"
// // Spiki-Spin
//     "chuayo.mp3",
//     "murugorureziru.mp3",
//     "squash.mp3"
};
