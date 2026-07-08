from pathlib import Path
p = Path("src/WiFiManager.h")
c = p.read_text(encoding="utf-8")

# Fix saveConfig
old_s = c[c.find("void saveConfig()"):c.find("void startAPMode()")]
new_s = '''    void saveConfig() {
        Serial.println("[Config] Saving...");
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
            serializeJson(doc, f);
            f.close();
            Serial.println("[Config] Saved OK");
        } else {
            Serial.println("[Config] ERROR: write failed");
        }
    }'''
c = c.replace(old_s, new_s)

# Fix loadConfig  
old_l = c[c.find("bool loadConfig()"):c.find("bool connectSTA()")]
new_l = '''    bool loadConfig() {
        File f = LittleFS.open(PATH_CONFIG_JSON, "r");
        if (!f) { Serial.println("[Config] No file"); return false; }
        Serial.print("[Config] size="); Serial.println((int)f.size());
        JsonDocument doc;
        if (deserializeJson(doc, f)) { Serial.println("[Config] bad JSON"); f.close(); return false; }
        f.close();
        _config.ssid = doc["wifi_ssid"] | "";
        _config.password = doc["wifi_password"] | "";
        Serial.print("[Config] SSID="); Serial.println(_config.ssid);
        if (_config.ssid.length() == 0) { Serial.println("[Config] empty SSID"); return false; }
        return true;
    }'''
c = c.replace(old_l, new_l)
p.write_text(c, encoding="utf-8")
print("fixed WiFiManager.h")
