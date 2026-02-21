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

WebServerManager::WebServerManager() : server(80) {}

void WebServerManager::setup() {
    server.on("/", [this]() { handleRoot(); });
    server.on("/trigger_btn_a", [this]() { handleBtnA(); });
    server.begin();
    Serial.println("HTTP server started");
}

void WebServerManager::loop() {
    server.handleClient();
}

void WebServerManager::setBtnACallback(std::function<void()> callback) {
    onBtnAPressed = callback;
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
