#include "WebServerManager.h"

// Define static member
const char WebServerManager::INDEX_HTML[] PROGMEM = R"rawliteral(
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
    input[type="text"] { padding: 10px; font-size: 16px; width: 80%; max-width: 300px; margin: 10px 0; }
  </style>
</head>
<body>
  <h1>M5Atom Echo Controller</h1>
  <button onclick="triggerBtnA()">Play</button>
  <hr>
  <h3>Audio Settings</h3>
  <form id="audioForm" onsubmit="event.preventDefault(); setAudioMode();">
    <input type="radio" id="random_all" name="mode" value="random_all" checked>
    <label for="random_all">Random All</label>
    <input type="radio" id="random_specified" name="mode" value="random_specified">
    <label for="random_specified">Random Specified</label><br>
    <input type="text" id="files" name="files" placeholder="aau.mp3,chuayo.mp3"><br>
    <button type="submit">Set Mode</button>
  </form>
  <script>
    function triggerBtnA() {
      fetch('/trigger_btn_a')
        .then(response => console.log('Button A Action Triggered'))
        .catch(error => console.error('Error:', error));
    }
    function setAudioMode() {
      const mode = document.querySelector('input[name="mode"]:checked').value;
      const files = document.getElementById('files').value;
      fetch(`/set_audio_mode?mode=${mode}&files=${encodeURIComponent(files)}`)
        .then(response => console.log('Audio Mode Set'))
        .catch(error => console.error('Error:', error));
    }
  </script>
</body>
</html>
)rawliteral";

WebServerManager::WebServerManager() : server(80) {}

void WebServerManager::setup() {
    server.on("/", [this]() { handleRoot(); });
    server.on("/trigger_btn_a", [this]() { handleBtnA(); });
    server.on("/set_audio_mode", [this]() { handleSetAudioMode(); });
    server.begin();
    Serial.println("HTTP server started");
}

void WebServerManager::loop() {
    server.handleClient();
}

void WebServerManager::setBtnACallback(std::function<void()> callback) {
    onBtnAPressed = callback;
}

void WebServerManager::setAudioModeCallback(std::function<void(const String&, const String&)> callback) {
    onAudioModeChanged = callback;
}

void WebServerManager::handleRoot() {
    server.send(200, "text/html", INDEX_HTML);
}

void WebServerManager::handleBtnA() {
    if (onBtnAPressed) {
        onBtnAPressed();
    }
    server.send(200, "text/plain", "OK");
}

void WebServerManager::handleSetAudioMode() {
    if (server.hasArg("mode")) {
        String mode = server.arg("mode");
        String files = server.hasArg("files") ? server.arg("files") : "";
        if (onAudioModeChanged) {
            onAudioModeChanged(mode, files);
        }
    }
    server.send(200, "text/plain", "OK");
}
