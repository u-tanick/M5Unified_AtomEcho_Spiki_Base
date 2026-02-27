#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include "Config.h"

class LedManager {
public:
    void setup();
    void loop();
    void setColor(CRGB col);
    void startRainbow();
    void stopRainbow();
    bool isRainbowActive();

private:
    static const int LED_PIN = 27;
    static const int NUM_LEDS = 1;
#ifdef USE_EXTERNAL_LED
    static const int EXT_LED_PIN = 32;
    // static const int NUM_EXT_LEDS = 29; // strip
    static const int NUM_EXT_LEDS = 37; // hex
#endif
    static const int BRIGHTNESS = 180;
    
    CRGB leds[NUM_LEDS];
#ifdef USE_EXTERNAL_LED
    CRGB ext_leds[NUM_EXT_LEDS];
#endif
    
    bool rainbowActive = false;
    uint8_t gHue = 0;
};
