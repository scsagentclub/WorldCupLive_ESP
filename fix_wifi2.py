from pathlib import Path

content = '''#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "Config.h"

class WiFiManager {
public:
    struct WiFiConfig {
        String ssid;
        String password;
    };

    WiFiManager() : _server(80), _apMode(false), _shouldConnect(false) {}

    bool begin() {
        if (!loadConfig()) {
            Serial.println("[WiFi] No saved config, AP mode");
            _apMode = true;
            startAPMode();
            return false;
        }
        Serial.println("[WiFi] Config found, connecting...");
        return connectSTA();
    }

    bool isConnected() { return WiFi.status() == WL_CONNECTED; }
    bool isAPMode() { return _apMode; }

    bool shouldConnect() {
        bool result = _shouldConnect;
        _shouldConnect = false;
        return result;
    }

    bool connect() {
        _server.close();
        WiFi.softAPdisconnect(true);
        delay(100);
        bool result = connectSTA();
        if (result) _apMode = false;
        return result;
    }

    String getIP() {
        if (_apMode) return WiFi.softAPIP().toString();
        return WiFi.localIP().toString();
    }

    void handleAPClient() {
        if (_apMode) _server.handleClient();
    }

    String getAPSSID() {
        return String(DEVICE_NAME) + "-" + String((uint32_t)ESP.getEfuseMac() & 0xFFFF, HEX);
    }

private:
    WebServer  _server;
    WiFiConfig _config;
    bool       _apMode;
    bool       _shouldConnect;

    bool connectSTA() {
        WiFi.disconnect(true, true);
        delay(200);
        WiFi.mode(WIFI_STA);
        WiFi.begin(_config.ssid.c_str(), _config.password.c_str());
        Serial.print("[WiFi] Connecting to "); Serial.println(_config.ssid);
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < WIFI_CONNECT_ATTEMPTS) {
            delay(500);
            Serial.print(".");
            attempts++;
        }
        Serial.println();
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("[WiFi] Failed, starting AP");
            _apMode = true;
            startAPMode();
            return false;
        }
        Serial.print("[WiFi] Connected! IP="); Serial.println(WiFi.localIP());
        return true;
    }

    bool loadConfig() {
        File f = LittleFS.open(PATH_CONFIG_JSON, "r");
        if (!f) { Serial.println("[Config] No file found"); return false; }
        Serial.print("[Config] File size="); Serial.println((int)f.size());
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, f);
        f.close();
        if (err) { Serial.println("[Config] Bad JSON"); return false; }
        _config.ssid = doc["wifi_ssid"] | "";
        _config.password = doc["wifi_password"] | "";
        Serial.print("[Config] SSID="); Serial.println(_config.ssid);
        if (_config.ssid.length() == 0) { Serial.println("[Config] Empty SSID"); return false; }
        return true;
    }

    void saveConfig() {
        Serial.print("[Config] Saving SSID="); Serial.println(_config.ssid);
        JsonDocument doc;
        doc["wifi_ssid"] = _config.ssid;
        doc["wifi_password"] = _config.password;
        doc["api_endpoint"] = API_ENDPOINT;
        doc["poll_interval"] = POLL_INTERVAL_MS / 1000;
        doc["sleep_timeout"] = SLEEP_TIMEOUT_MS / 1000;
        doc["volume"] = 80;
        doc["vibration"] = true;
        File f = LittleFS.open(PATH_CONFIG_JSON, "w");
        if (f) {
            size_t written = serializeJson(doc, f);
            f.close();
            Serial.print("[Config] Wrote "); Serial.print((int)written); Serial.println(" bytes");
        } else {
            Serial.println("[Config] ERROR: write failed");
        }
    }

    void startAPMode() {
        WiFi.mode(WIFI_AP);
        String ssid = getAPSSID();
        WiFi.softAP(ssid.c_str(), "12345678");
        _server.on("/", HTTP_GET, [this]() { handleRoot(); });
        _server.on("/config", HTTP_POST, [this]() { handleConfig(); });
        _server.begin();
    }

    void handleRoot() {
        String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>WorldCupLive-ESP Setup</title>
<style>
body { font-family: Arial; background: #0B3D0B; color: #fff; padding: 20px; text-align: center; }
input { width: 80%; padding: 10px; margin: 10px 0; border-radius: 5px; border: none; }
button { background: #FFD700; color: #000; padding: 12px 30px; border: none; border-radius: 5px; font-size: 16px; }
.logo { font-size: 24px; color: #FFD700; margin-bottom: 20px; }
</style>
</head>
<body>
<div class="logo">WorldCupLive-ESP</div>
<h3>WiFi Configuration</h3>
<form action="/config" method="post">
<input type="text" name="ssid" placeholder="WiFi Name (SSID)" required><br>
<input type="password" name="password" placeholder="WiFi Password" required><br>
<button type="submit">Connect</button>
</form>
</body>
</html>
)rawliteral";
        _server.send(200, "text/html", html);
    }

    void handleConfig() {
        if (_server.hasArg("ssid") && _server.hasArg("password")) {
            _config.ssid = _server.arg("ssid");
            _config.password = _server.arg("password");
            saveConfig();
            String html = R"rawliteral(
<!DOCTYPE html>
<html><head><meta charset="UTF-8"></head>
<body style="background:#0B3D0B;color:#fff;text-align:center;padding:50px;">
<h2 style="color:#FFD700;">Configuration Saved!</h2>
<p>Device is connecting to WiFi...</p>
</body></html>
)rawliteral";
            _server.send(200, "text/html", html);
            _shouldConnect = true;
        } else {
            _server.send(400, "text/plain", "Missing parameters");
        }
    }
};

#endif
'''

Path("src/WiFiManager.h").write_text(content, encoding="utf-8")
print("WiFiManager.h rewritten")
