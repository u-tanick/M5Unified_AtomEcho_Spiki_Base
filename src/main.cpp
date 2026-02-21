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
#include <WebServer.h>

// #define USE_SERVO

WebServer server(80);
bool webBtnAPressed = false;

void handleRoot();
void handleBtnA();
void performBtnAAction();
void playRandomMP3();

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>M5Atom Echo Controller</title>
  <style>
    body { font-family: Arial, sans-serif; text-align: center; padding: 20px; }
    button { padding: 15px 30px; font-size: 20px; cursor: pointer; background-color: #007bff; color: white; border: none; border-radius: 5px; }
    button:active { background-color: #0056b3; }
  </style>
</head>
<body>
  <h1>M5Atom Echo Controller</h1>
  <button onclick="triggerBtnA()">Play Random MP3</button>
  <script>
    function triggerBtnA() {
      fetch('/trigger_btn_a')
        .then(response => {
           console.log('Button A Action Triggered');
        })
        .catch(error => console.error('Error:', error));
    }
  </script>
</body>
</html>
)rawliteral";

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
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  set_led_color(CRGB::Black);

  M5.Speaker.setVolume(200);
//   audioLogger = &Serial;
   mp3 = new AudioGeneratorMP3();
//   mp3->RegisterStatusCB(StatusCallback, (void*)"mp3");
//   mp3->begin(buff, &out);

#ifdef USE_SERVO
// サーボ初期化
  myServo.setPeriodHertz(50); // Standard 50hz servo
  // FS90R Pulse Width Range: 700us - 2300us (Approx)
  // 90 = Stop, <90 = Rotate CW/CCW, >90 = Rotate CCW/CW
  myServo.attach(SERVO_PIN, 700, 2300); 
  myServo.write(90); // Stop
#endif

server.on("/", handleRoot);
  server.on("/trigger_btn_a", handleBtnA);
  server.begin();
  Serial.println("HTTP server started");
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

void performBtnAAction() {
  M5.Speaker.tone(1000, 100);
  
#ifdef USE_SERVO
  // サーボ動作テスト (FS90R)
  // 0: Max speed one direction, 180: Max speed other direction, 90: Stop
  myServo.write(0);   // Rotate
  delay(300);
  myServo.write(180); // Reverse
  delay(300);
  myServo.write(90);  // Stop
  delay(200);
#endif
  // M5.Speaker.end(); // Do not stop speaker if we want to play MP3 immediately after

  if (mp3->isRunning()) mp3->stop();
  playRandomMP3();
}

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleBtnA() {
  webBtnAPressed = true;
  server.send(200, "text/plain", "OK");
}

void loop()
{
  static int lastms = 0;
  
  server.handleClient();
  M5.update();
  
  if (M5.BtnA.wasPressed() || webBtnAPressed)
  {
    webBtnAPressed = false;
    performBtnAAction();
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
