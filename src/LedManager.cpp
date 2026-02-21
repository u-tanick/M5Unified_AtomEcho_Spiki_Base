#include "LedManager.h"

void LedManager::setup() {
    FastLED.addLeds<SK6812, LED_PIN, GRB>(leds, NUM_LEDS);
#ifdef USE_EXTERNAL_LED
    FastLED.addLeds<SK6812, EXT_LED_PIN, GRB>(ext_leds, NUM_EXT_LEDS);
#endif
  
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.show();
    setColor(CRGB::Green);
}

void LedManager::setColor(CRGB col){
    leds[0] = col;
#ifdef USE_EXTERNAL_LED
    fill_solid(ext_leds, NUM_EXT_LEDS, col);
#endif
    FastLED.show();
}

void LedManager::startRainbow() {
    rainbowActive = true;
}

void LedManager::stopRainbow() {
    Serial.println("Stopping Rainbow");
    rainbowActive = false;
    setColor(CRGB::Black);
}

bool LedManager::isRainbowActive() {
    return rainbowActive;
}

void LedManager::loop() {
    // 虹色アニメーション処理 (Rainbow Cycle)
    if (rainbowActive) {
#ifdef USE_EXTERNAL_LED
    fill_rainbow_circular(ext_leds, NUM_EXT_LEDS, gHue, false);
    FastLED.show();  // Updated LED color.
    EVERY_N_MILLISECONDS(20)
    {
        gHue++;
    }  // The program is executed every 20 milliseconds.
#endif
    }
}
