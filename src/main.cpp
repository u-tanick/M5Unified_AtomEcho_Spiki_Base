#include <Arduino.h>
#include <M5Unified.h>
#include <SPIFFS.h>
#include "AudioFileSourceSPIFFS.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputM5Speaker.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <FastLED.h>

//機能仕様フラグ
#define USE_SERVO     // サーボ
#define USE_EXT_LED   // 外部LED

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

// Static IP Configuration
IPAddress local_IP(192, 168, 11, 50);
IPAddress gateway(192, 168, 11, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);   // optional
IPAddress secondaryDNS(8, 8, 4, 4); // optional

// サーボ設定
#define SERVO_PIN 26 // Grove Port (Yellow Wire)

// 外部LED設定
#ifdef USE_EXT_LED
// 外部LEDテープ用ピン番号 (Grove白線)
#define EXT_LED_PIN 32
// 外部LEDテープのLED数 (必要に応じて変更してください)
#define NUM_EXT_LEDS 30
#endif

#ifdef USE_SERVO
Servo myServo;
#endif

// 非同期サーボ制御用変数
bool servoActive = false;
bool rainbowActive = false; // 虹色モードフラグ
uint8_t gHue = 0; // 虹色アニメーション用色相
unsigned long servoStartTime = 0;
unsigned long lastServoUpdate = 0;
int servoDirection = 0;
const unsigned long SERVO_DURATION = 3000;

// サーボ回転速度設定 (FS90R: 90=停止)
// 0(最速) <--- 90(停止) ---> 180(最速)
// 速度を落とす場合は 90 に近づけてください (例: 80, 100)
const int SERVO_SPEED_A = 75;   // 方向A (0~89)
const int SERVO_SPEED_B = 105; // 方向B (91~180)

// LED設定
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
#ifdef USE_EXT_LED
CRGB ext_leds[NUM_EXT_LEDS];
#endif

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
#ifdef USE_EXT_LED
  fill_solid(ext_leds, NUM_EXT_LEDS, col);
#endif
  FastLED.show();
}

/// set M5Speaker virtual channel (0-7)
static constexpr uint8_t m5spk_virtual_channel = 0;
static AudioOutputM5Speaker out(&M5.Speaker, m5spk_virtual_channel);
AudioGeneratorMP3 *mp3;
AudioFileSourceSPIFFS *fileFS;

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
  // 外部LEDテープの初期化 (SK6812に戻す)
#ifdef USE_EXT_LED
  FastLED.addLeds<SK6812, EXT_LED_PIN, COLOR_ORDER>(ext_leds, NUM_EXT_LEDS);
#endif
  
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.show();
  set_led_color(CRGB::Green);

  Serial.println("Connecting to WiFi");
  WiFi.disconnect();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  
  // Apply Static IP
  if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
    Serial.println("STA Failed to configure");
  }
  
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
     // fileFS->close(); // AudioFileSourceSPIFFS destructor might handle this
     delete fileFS;
  }
  fileFS = new AudioFileSourceSPIFFS(selectedFile.c_str());
  
  // M5.Speaker must be active for AudioOutputM5Speaker
  M5.Speaker.begin(); 
  mp3->begin(fileFS, &out);
}

void performBtnAAction() {
  M5.Speaker.tone(1000, 100);
  rainbowActive = true; // 虹色モード開始
  
#ifdef USE_SERVO
  // サーボ動作開始（非同期）
  servoActive = true;
  servoStartTime = millis();
  lastServoUpdate = 0; // すぐに動くようにトリガー
#endif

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
  server.handleClient();
  M5.update();
  
  if (M5.BtnA.wasPressed() || webBtnAPressed)
  {
    webBtnAPressed = false;
    performBtnAAction();
  }

  // サーボ非同期制御
#ifdef USE_SERVO
  if (servoActive) {
    if (millis() - servoStartTime > SERVO_DURATION) {
       myServo.write(90); // Stop
       servoActive = false;
    } else {
       if (millis() - lastServoUpdate > 1000) { // 1秒間隔で反転
         lastServoUpdate = millis();
         servoDirection = !servoDirection;
         myServo.write(servoDirection ? SERVO_SPEED_A : SERVO_SPEED_B);
       }
    }
  }
#endif

  if (mp3->isRunning()) {
    if (!mp3->loop()) {
      mp3->stop();
      
      Serial.println("mp3 stop");
      rainbowActive = false; // 虹色モード終了
      set_led_color(CRGB::Black);
    }
    // delay(1); // ループを遅くしないように削除、または最小限に
  }

  // 虹色アニメーション処理 (Rainbow Cycle)
  if (rainbowActive) {
    // テープ全体で虹が一周するように色相の差分(deltaHue)を計算
#ifdef USE_EXT_LED
    uint8_t deltaHue = 256 / NUM_EXT_LEDS;
    if (deltaHue == 0) deltaHue = 1;

    fill_rainbow(ext_leds, NUM_EXT_LEDS, gHue, deltaHue);
#endif
    
    // 内蔵LEDも連動（サイクルの先頭の色）
    leds[0] = CHSV(gHue, 255, 255);
    
    FastLED.show();
    
    // アニメーション速度調整
    EVERY_N_MILLISECONDS(20) { 
      gHue++; // 色相を回転
    }
  }
}
