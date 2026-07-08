#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <vector>

#include "Config.h"
#include "WiFiManager.h"
#include "MatchAPI.h"
#include "MatchDisplay.h"
#include "AudioManager.h"
#include "AlertManager.h"
#include "InputManager.h"

// ============== Global Instances ==============
WiFiManager   wifiManager;
MatchAPI      matchAPI;
MatchDisplay  display;
AudioManager  audioManager;
AlertManager  alertManager;
InputManager  inputManager;

// ============== State Variables ==============
AppState                 gState = STATE_BOOT;
std::vector<MatchData>   gMatches;
int                      gCurrentMatchIndex = 0;
unsigned long            gLastPollTime = 0;
unsigned long            gLastActivityTime = 0;
bool                     gScreenOn = true;
int                      gApiFailCount = 0;
bool                     gNeedsRedraw = false;

// ============== Forward Declarations ==============
void playBootAnimation();
void handleButton(InputManager::ButtonEvent btn);
void fetchAndUpdate();
void handleWiFiConnect();

static void initM5StickS3() {
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    cfg.fallback_board = m5::board_t::board_M5StickS3;
    cfg.internal_imu = false;
    cfg.internal_mic = false;
    cfg.internal_spk = true;
    cfg.led_brightness = 0;
    M5.begin(cfg);

    M5.Display.setRotation(0);
    M5.Display.setBrightness(DISPLAY_BRIGHTNESS);
}

// ============== Setup ==============
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.printf("\n[Boot] v%s - WorldCupLive-ESP (M5StickS3)\n", FIRMWARE_VERSION);

    initM5StickS3();

    auto board = M5.getBoard();
    Serial.printf("[Board] %d (expected %d for M5StickS3)\n",
                  (int)board, (int)m5::board_t::board_M5StickS3);
    Serial.printf("[Display] %dx%d  PSRAM=%uKB  Heap=%uKB\n",
                  M5.Display.width(), M5.Display.height(),
                  ESP.getPsramSize() / 1024, ESP.getFreeHeap() / 1024);

    if (!LittleFS.begin()) {
        Serial.println("[FS] Formatting LittleFS...");
        LittleFS.format();
        LittleFS.begin();
    }

    display.begin();
    audioManager.begin();
    alertManager.begin();
    inputManager.begin();

    playBootAnimation();

    gState = STATE_WIFI_CONNECT;
    if (!wifiManager.begin()) {
        gState = STATE_AP_CONFIG;
        display.showAPConfigScreen(wifiManager.getAPSSID(), wifiManager.getIP());
    } else {
        gState = STATE_FETCH_MATCH;
        matchAPI.resetScores();
        display.showMessage("WiFi Connected!", 1000);
        gLastActivityTime = millis();
    }

    gLastActivityTime = millis();
    Serial.println("[Boot] Complete");
}

// ============== Main Loop ==============
void loop() {
    M5.update();

    alertManager.update();

    InputManager::ButtonEvent btn = inputManager.update();
    if (btn != InputManager::BTN_NONE) {
        gLastActivityTime = millis();
        if (!gScreenOn) {
            display.wakeUp();
            gScreenOn = true;
            gNeedsRedraw = true;
            gLastPollTime = 0;  // force immediate poll
        }
        handleButton(btn);
    }

    if (gState == STATE_AP_CONFIG) {
        wifiManager.handleAPClient();

        if (wifiManager.shouldConnect()) {
            handleWiFiConnect();
        }

        static unsigned long lastAPRefresh = 0;
        if (millis() - lastAPRefresh > 2000) {
            lastAPRefresh = millis();
            display.showAPConfigScreen(wifiManager.getAPSSID(), wifiManager.getIP());
        }

        delay(50);
        return;
    }

    if (gScreenOn && (millis() - gLastActivityTime > SLEEP_TIMEOUT_MS)) {
        display.drawSleepScreen();
        gScreenOn = false;
    }

    if (!gScreenOn) {
        delay(100);
        return;
    }

    if (!wifiManager.isConnected()) {
        display.showOffline();
        static unsigned long lastReconnect = 0;
        if (millis() - lastReconnect > 5000) {
            lastReconnect = millis();
            WiFi.reconnect();
        }
        delay(1000);
        return;
    }

    // Force redraw on wake or when poll timer fires
    if (gNeedsRedraw || (millis() - gLastPollTime > POLL_INTERVAL_MS)) {
        gLastPollTime = millis();
        gNeedsRedraw = false;
        fetchAndUpdate();
    }

    delay(50);
}

void handleWiFiConnect() {
    Serial.println("[WiFi] Connecting from config...");
    display.showMessage("Connecting...", 0);

    if (wifiManager.connect()) {
        gState = STATE_FETCH_MATCH;
        matchAPI.resetScores();
        display.showMessage("WiFi OK!", 1500);
        gLastPollTime = 0;
        gLastActivityTime = millis();
    } else {
        display.showMessage("WiFi Failed!", 2000);
        gState = STATE_AP_CONFIG;
        delay(500);
        display.showAPConfigScreen(wifiManager.getAPSSID(), wifiManager.getIP());
    }
}

void playBootAnimation() {
    for (int i = 0; i < BOOT_ANIM_FRAMES; i++) {
        display.showBootFrameAnimated(i, BOOT_ANIM_FRAMES);
        audioManager.playBootFrameSound(i);
        delay(BOOT_ANIM_FRAME_MS);
    }
    delay(120);
}

void handleButton(InputManager::ButtonEvent btn) {
    switch (btn) {
        case InputManager::BTN_A_SHORT:
            gLastPollTime = 0;
            gNeedsRedraw = true;
            break;

        case InputManager::BTN_A_LONG:
            if (gMatches.size() > 1) {
                gCurrentMatchIndex = (gCurrentMatchIndex + 1) % gMatches.size();
                display.showMatch(gMatches[gCurrentMatchIndex], gCurrentMatchIndex, gMatches.size());
            }
            break;

        case InputManager::BTN_B_SHORT:
            matchAPI.resetScores();
            break;

        case InputManager::BTN_B_LONG:
            ESP.restart();
            break;

        default:
            break;
    }
}

void fetchAndUpdate() {
    std::vector<MatchData> fresh;
    bool changed = matchAPI.fetchMulti(fresh);

    if (!changed && gMatches.size() > 0) {
        gApiFailCount = 0;
        // Still redraw current match to ensure display is fresh after wake
        if (gMatches.size() > 0) {
            display.showMatch(gMatches[gCurrentMatchIndex], gCurrentMatchIndex, gMatches.size());
        }
        return;
    }

    if (fresh.size() == 0) {
        gApiFailCount++;
        Serial.printf("[API] Fetch failed (%d consecutive)\n", gApiFailCount);
        if (gMatches.size() == 0) {
            display.showNoMatch();
        }
        return;
    }

    gApiFailCount = 0;
    gMatches = std::move(fresh);

    if (gCurrentMatchIndex >= (int)gMatches.size()) {
        gCurrentMatchIndex = 0;
    }

    MatchData& current = gMatches[gCurrentMatchIndex];

    bool isHomeGoal = true;
    if (matchAPI.checkGoal(current, isHomeGoal)) {
        // Play audio immediately (non-blocking tone)
        alertManager.goalAlert(audioManager);
        // Show visual celebration
        display.showGoalAlert(isHomeGoal);
        // Keep goal alert on screen before returning to match display
        delay(1800);
    }

    String newStatus;
    if (matchAPI.checkStatusChange(current, newStatus)) {
        MatchStatus s = parseMatchStatus(newStatus);
        if (s == STATUS_HALF_TIME) {
            audioManager.playHalfTime();
        } else if (s == STATUS_FULL_TIME) {
            alertManager.fullTimeAlert(audioManager);
        }
    }

    display.showMatch(current, gCurrentMatchIndex, gMatches.size());
}
