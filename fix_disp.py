from pathlib import Path
p = Path("src/MatchDisplay.h")
c = p.read_text(encoding="utf-8")
old = c[c.find("void loadTeamsCache()"):c.find("void clear(uint16_t")]
new = '''    void loadTeamsCache() {
        _teams.clear();
        File f = LittleFS.open(PATH_TEAMS_JSON, "r");
        if (!f) { Serial.println("[Teams] not found"); return; }
        Serial.print("[Teams] size="); Serial.println((int)f.size());
        JsonDocument doc;
        if (deserializeJson(doc, f)) { Serial.println("[Teams] bad JSON"); f.close(); return; }
        f.close();
        JsonArray teams = doc["teams"].as<JsonArray>();
        for (JsonObject team : teams) {
            const char* n = team["name"];
            const char* fl = team["flag"];
            if (n && fl) {
                const char* nc = team["name_cn"] | "";
                const char* cd = team["code"] | "";
                _teams.push_back({String(n), String(nc), String(PATH_FLAGS) + String(fl), String(cd)});
            }
        }
        Serial.print("[Teams] cached "); Serial.println((int)_teams.size());
    }'''
c = c.replace(old, new)
p.write_text(c, encoding="utf-8")
print("fixed loadTeamsCache")
