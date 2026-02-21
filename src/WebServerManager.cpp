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
  </style>
</head>
<body>
  <h1>M5Atom Echo Controller</h1>
  <button onclick="triggerBtnA()">Play</button>
  <hr>
  <h3>Audio Settings</h3>
  <form id="audioForm" onsubmit="event.preventDefault(); setAudioMode();">
    <input type="radio" id="random" name="mode" value="random" checked>
    <label for="random">Random</label>
    <input type="radio" id="single" name="mode" value="single">
    <label for="single">Single</label>
    <input type="text" id="file" name="file" placeholder="filename.mp3">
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
      const file = document.getElementById('file').value;
      fetch(`/set_audio_mode?mode=${mode}&file=${file}`)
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
        String file = server.hasArg("file") ? server.arg("file") : "";
        if (onAudioModeChanged) {
            onAudioModeChanged(mode, file);
        }
    }
    server.send(200, "text/plain", "OK");
}
