#ifndef MATCH_API_H
#define MATCH_API_H

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <vector>
#include "Config.h"

struct MatchData {
    int id;
    String homeTeam;
    String awayTeam;
    String startTime;
    String stage;
    String status;
    int homeScore;
    int awayScore;
    String groupName;
    int matchday;
    String timeElapsed;
    String homeScorers;
    String awayScorers;
    String updatedAt;
};

class MatchAPI {
public:
    MatchAPI() : _lastHomeScore(-1), _lastAwayScore(-1), _lastStatus(""), _lastHash(0), _consecutiveFails(0) {}

    bool fetch(MatchData& out) {
        String payload;
        if (!httpGet(payload)) return false;

        return parse(payload, out);
    }

    // Returns true if data changed since last fetch
    bool fetchMulti(std::vector<MatchData>& out) {
        String payload;
        if (!httpGet(payload)) return false;

        // Quick change detection: hash the payload
        uint32_t newHash = hash(payload);
        if (newHash == _lastHash && _lastHash != 0) {
            return false;  // no change
        }
        _lastHash = newHash;

        return parseMulti(payload, out);
    }

    bool checkGoal(const MatchData& current, bool& isHomeGoal) {
        if (_lastHomeScore < 0 || _lastAwayScore < 0) {
            _lastHomeScore = current.homeScore;
            _lastAwayScore = current.awayScore;
            _lastStatus = current.status;
            return false;
        }

        bool goal = false;
        if (current.homeScore > _lastHomeScore) {
            goal = true;
            isHomeGoal = true;
        } else if (current.awayScore > _lastAwayScore) {
            goal = true;
            isHomeGoal = false;
        }

        _lastHomeScore = current.homeScore;
        _lastAwayScore = current.awayScore;
        _lastStatus = current.status;

        return goal;
    }

    bool checkStatusChange(const MatchData& current, String& newStatus) {
        if (_lastStatus != current.status && _lastStatus != "") {
            newStatus = current.status;
            _lastStatus = current.status;
            return true;
        }
        _lastStatus = current.status;
        return false;
    }

    void resetScores() {
        _lastHomeScore = -1;
        _lastAwayScore = -1;
        _lastStatus = "";
        _lastHash = 0;
        _consecutiveFails = 0;
    }

private:
    int _lastHomeScore;
    int _lastAwayScore;
    String _lastStatus;
    uint32_t _lastHash;
    int _consecutiveFails;

    // Centralized HTTP GET with SSL bypass, timeout, and retry logic
    bool httpGet(String& payload) {
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("[API] WiFi not connected");
            return false;
        }

        for (int retry = 0; retry < 3; retry++) {
            if (retry > 0) {
                Serial.printf("[API] Retry %d/3...\n", retry);
                delay(1000);
            }

            HTTPClient http;
            http.setTimeout(HTTP_TIMEOUT_MS);

            WiFiClientSecure* client = new WiFiClientSecure;
            if (client) {
                // Accept any certificate (required for many HTTPS endpoints on ESP32)
                client->setInsecure();
            }

            bool begun = http.begin(*client, API_ENDPOINT);
            if (!begun) {
                Serial.println("[API] HTTP begin failed");
                delete client;
                continue;
            }

            int code = http.GET();
            if (code != 200) {
                Serial.printf("[API] HTTP %d for %s\n", code, API_ENDPOINT);
                http.end();
                delete client;
                continue;
            }

            payload = http.getString();
            http.end();
            delete client;

            if (payload.length() == 0) {
                Serial.println("[API] Empty response body");
                continue;
            }

            Serial.printf("[API] Got %d bytes\n", payload.length());
            _consecutiveFails = 0;
            return true;
        }

        _consecutiveFails++;
        Serial.printf("[API] All retries failed (%d consecutive)\n", _consecutiveFails);
        return false;
    }

    // Simple FNV-1a style hash for payload change detection
    static uint32_t hash(const String& s) {
        uint32_t h = 2166136261u;
        for (size_t i = 0; i < s.length(); i++) {
            h ^= (uint8_t)s[i];
            h *= 16777619u;
        }
        return h;
    }

    bool parse(const String& payload, MatchData& out) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, payload);
        if (err) {
            Serial.printf("[API] JSON parse error: %s\n", err.c_str());
            return false;
        }

        if (doc["code"].as<int>() != 200) {
            Serial.printf("[API] Server code: %d\n", doc["code"].as<int>());
            return false;
        }

        JsonObject data = doc["data"];
        if (data.isNull()) {
            Serial.println("[API] 'data' field is null");
            return false;
        }

        fillMatchData(data, out);
        return true;
    }

    bool parseMulti(const String& payload, std::vector<MatchData>& out) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, payload);
        if (err) {
            Serial.printf("[API] JSON parse error (multi): %s\n", err.c_str());
            return false;
        }

        if (doc["code"].as<int>() != 200) {
            Serial.printf("[API] Server code: %d\n", doc["code"].as<int>());
            return false;
        }

        JsonArray arr = doc["data"];
        if (arr.isNull()) {
            // Single object fallback
            MatchData m;
            if (parseSingle(doc["data"], m)) {
                out.push_back(m);
            }
            return out.size() > 0;
        }

        for (JsonObject obj : arr) {
            MatchData m;
            fillMatchData(obj, m);
            out.push_back(m);
        }

        Serial.printf("[API] Parsed %d matches\n", out.size());
        return out.size() > 0;
    }

    bool parseSingle(JsonVariant v, MatchData& out) {
        if (!v.is<JsonObject>()) return false;
        fillMatchData(v.as<JsonObject>(), out);
        return true;
    }

    void fillMatchData(JsonObject data, MatchData& out) {
        out.id = data["id"] | 0;
        out.homeTeam = data["home_team"] | "Unknown";
        out.awayTeam = data["away_team"] | "Unknown";
        out.startTime = data["start_time"] | "";
        out.stage = data["stage"] | "";
        out.status = data["status"] | "";
        out.homeScore = data["home_score"] | 0;
        out.awayScore = data["away_score"] | 0;
        out.groupName = data["group_name"] | "";
        out.matchday = data["matchday"] | 0;
        out.timeElapsed = data["time_elapsed"] | "";
        out.homeScorers = data["home_scorers"] | "";
        out.awayScorers = data["away_scorers"] | "";
        out.updatedAt = data["updated_at"] | "";
    }
};

#endif