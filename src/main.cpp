#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>
#include <SPIFFS.h>

#include <AudioOutput.h>
#include "AudioFileSourceICYStream.h"
#include "AudioFileSourceBuffer.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputM5Speaker.h"
#include "AudioFileSourceHTTPSStream.h"
#include "AudioFileSourceSPIFFS.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "rootCACertificate.h"
#include "rootCAgoogle.h"
#include <ArduinoJson.h>
#include "Audio.h"
#include <deque>
#include <FastLED.h>
#include <ESP32Servo.h>

//const char *SSID = "YOUR_WIFI_SSID";
//const char *PASSWORD = "YOUR_WIFI_PASSWORD";
const char *SSID = "Buffalo-UK-24";
const char *PASSWORD = "catWalk59@bflo24";

// サーボ設定
Servo myServo;
#define SERVO_PIN 26 // Grove Port (Yellow Wire)

// LEDストリップのピン番号
#define LED_PIN     27
// LEDストリップのLED数
#define NUM_LEDS    1
// 明るさ
#define BRIGHTNESS 180
// LEDストリップの色の並び順
#define COLOR_ORDER GRB
// FastLEDライブラリの初期化
CRGB leds[NUM_LEDS];

const char *URL="http://gitfile.oss-cn-beijing.aliyuncs.com/11-fanfare.mp3";

// CRGB::Pink
// CRGB::Yellow
// CRGB::MidnightBlue
// CRGB::Red
// CRGB::LightBlue
// CRGB::Orange
// CRGB::Magenta
// CRGB::MediumBlue
void set_led_color(CRGB col){
  leds[0] = col;
  FastLED.show();
}

/// set M5Speaker virtual channel (0-7)
static constexpr uint8_t m5spk_virtual_channel = 0;
static AudioOutputM5Speaker out(&M5.Speaker, m5spk_virtual_channel);
AudioGeneratorMP3 *mp3;
AudioFileSourceICYStream *file;
AudioFileSourceBuffer *buff;
AudioFileSourceSPIFFS *fileFS;

void playMP3(AudioFileSourceBuffer *buff){
  mp3->begin(buff, &out);
}

// Called when a metadata event occurs (i.e. an ID3 tag, an ICY block, etc.
void MDCallback(void *cbData, const char *type, bool isUnicode, const char *string)
{
  const char *ptr = reinterpret_cast<const char *>(cbData);
  (void) isUnicode; // Punt this ball for now
  // Note that the type and string may be in PROGMEM, so copy them to RAM for printf
  char s1[32], s2[64];
  strncpy_P(s1, type, sizeof(s1));
  s1[sizeof(s1)-1]=0;
  strncpy_P(s2, string, sizeof(s2));
  s2[sizeof(s2)-1]=0;
  Serial.printf("METADATA(%s) '%s' = '%s'\n", ptr, s1, s2);
  Serial.flush();
}

// Called when there's a warning or error (like a buffer underflow or decode hiccup)
void StatusCallback(void *cbData, int code, const char *string)
{
  const char *ptr = reinterpret_cast<const char *>(cbData);
  // Note that the string may be in PROGMEM, so copy it to RAM for printf
  char s1[64];
  strncpy_P(s1, string, sizeof(s1));
  s1[sizeof(s1)-1]=0;
  Serial.printf("STATUS(%s) '%d' = '%s'\n", ptr, code, s1);
  Serial.flush();
}

void setup()
{
  auto cfg = M5.config();

  cfg.external_spk = true;    /// use external speaker (SPK HAT / ATOMIC SPK)
//cfg.external_spk_detail.omit_atomic_spk = true; // exclude ATOMIC SPK
//cfg.external_spk_detail.omit_spk_hat    = true; // exclude SPK HAT

  M5.begin(cfg);

  { /// custom setting
    auto spk_cfg = M5.Speaker.config();
    /// Increasing the sample_rate will improve the sound quality instead of increasing the CPU load.
    spk_cfg.sample_rate = 96000; // default:64000 (64kHz)  e.g. 48000 , 50000 , 80000 , 96000 , 100000 , 128000 , 144000 , 192000 , 200000
    spk_cfg.task_pinned_core = APP_CPU_NUM;
    M5.Speaker.config(spk_cfg);
  }
  M5.Speaker.begin();

  SPIFFS.begin(true);

  FastLED.addLeds<SK6812, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.show();
  set_led_color(CRGB::Green);

  Serial.println("Connecting to WiFi");
  WiFi.disconnect();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);  
  WiFi.begin(SSID, PASSWORD);

  M5.update();
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("...Connecting to WiFi");
    delay(1000);   
  }
  Serial.println("Connected");
  set_led_color(CRGB::Black);

  M5.Speaker.setVolume(200);
//   audioLogger = &Serial;
   mp3 = new AudioGeneratorMP3();
//   mp3->RegisterStatusCB(StatusCallback, (void*)"mp3");
//   mp3->begin(buff, &out);

  // サーボ初期化
  myServo.setPeriodHertz(50); // Standard 50hz servo
  // FS90R Pulse Width Range: 700us - 2300us (Approx)
  // 90 = Stop, <90 = Rotate CW/CCW, >90 = Rotate CCW/CW
  myServo.attach(SERVO_PIN, 700, 2300); 
  myServo.write(90); // Stop

  // // ジェスチャユニット初期設定
  // while(paj.begin() != 0){
  //   Serial.println("initial PAJ7620U2 failure!");
  //   delay(500);
  // }
  // Serial.println("PAJ7620U2 initialized");
}

void playRandomMP3() {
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
  // Ensure the path starts with /mp3/
  String selectedFile = mp3Files[randomIndex];
  if (!selectedFile.startsWith("/")) {
    selectedFile = "/mp3/" + selectedFile;
  } else if (!selectedFile.startsWith("/mp3/")) {
    selectedFile = "/mp3" + selectedFile;
  }
  
  Serial.printf("Playing: %s\n", selectedFile.c_str());

  if (fileFS) {
     fileFS->close();
     delete fileFS;
  }
  fileFS = new AudioFileSourceSPIFFS(selectedFile.c_str());
  
  // M5.Speaker must be active for AudioOutputM5Speaker
  M5.Speaker.begin(); 
  mp3->begin(fileFS, &out);
}

void loop()
{
  static int lastms = 0;

  // // ジェスチャユニット設定
  // DFRobot_PAJ7620U2::eGesture_t gesture = paj.getGesture();
  // if(gesture != paj.eGestureNone ){
  // /* 
  //   * "None","Right","Left", "Up", "Down", "Forward", "Backward", "Clockwise", "Anti-Clockwise", "Wave",
  //   * "WaveSlowlyDisorder", "WaveSlowlyLeftRight", "WaveSlowlyUpDown", "WaveSlowlyForwardBackward"
  // */
  //   String description  = paj.gestureDescription(gesture);
  //   Serial.println("Gesture = " + description);

  //   String response = exec_VVOX(1);
  //   if(response != "") {
  //     set_led_color(CRGB::Blue);
  //     //M5.Speaker.begin();
  //     Voicevox_tts((char*)response.c_str(), (char*)TTS_PARMS.c_str());             
  //   }
  // }

  M5.update();
  if (M5.BtnA.wasPressed())
  {
    M5.Speaker.tone(1000, 100);
    
    // サーボ動作テスト (FS90R)
    // 0: Max speed one direction, 180: Max speed other direction, 90: Stop
    myServo.write(0);   // Rotate
    delay(300);
    myServo.write(180); // Reverse
    delay(300);
    myServo.write(90);  // Stop

    delay(200);

    // M5.Speaker.end(); // Do not stop speaker if we want to play MP3 immediately after

    if (mp3->isRunning()) mp3->stop();
    playRandomMP3();
  }

  if (mp3->isRunning()) {
    if (!mp3->loop()) {
      mp3->stop();
      if(file != nullptr){delete file; file = nullptr;}
      Serial.println("mp3 stop");
      set_led_color(CRGB::Black);
    }
    delay(1);
  }
}
