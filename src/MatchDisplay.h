#ifndef MATCH_DISPLAY_H
#define MATCH_DISPLAY_H

#include <M5Unified.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <vector>
#include <cstdint>
#include "Config.h"

struct TeamInfo {
    String name;
    String name_cn;
    String flagPath;
    String code;
};

class MatchDisplay {
private:
    std::vector<TeamInfo> _teams;
    bool _cacheLoaded;
    LGFX_Sprite* _canvas;  // off-screen buffer in PSRAM

    static constexpr int W = SCREEN_WIDTH;
    static constexpr int H = SCREEN_HEIGHT;

    // ========== Team cache ==========
    void loadTeamsCache() {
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
    }

    String findFlagPath(const String& teamName) {
        if (teamName.length() == 0) return "";
        for (auto& t : _teams) if (t.name_cn == teamName) return t.flagPath;
        for (auto& t : _teams) if (t.name == teamName) return t.flagPath;
        for (auto& t : _teams) if (t.name.indexOf(teamName) >= 0 || teamName.indexOf(t.name) >= 0) return t.flagPath;
        for (auto& t : _teams) if (t.code == teamName) return t.flagPath;
        return "";
    }

    String getDisplayName(const String& cnName) {
        for (auto& t : _teams) if (t.name_cn == cnName) return t.name;
        return cnName;
    }

    // ========== BMP helpers (draw to canvas) ==========
    static uint32_t readU32LE(File& f) {
        uint8_t b[4]; f.read(b, 4);
        return (uint32_t)b[0] | ((uint32_t)b[1]<<8) | ((uint32_t)b[2]<<16) | ((uint32_t)b[3]<<24);
    }
    static uint16_t readU16LE(File& f) {
        uint8_t b[2]; f.read(b, 2);
        return (uint16_t)b[0] | ((uint16_t)b[1]<<8);
    }
    static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
        return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    }

    void drawFlag(LGFX_Sprite* g, const String& path, int x, int y, int maxW, int maxH) {
        if (!g) return;
        if (path.length() == 0 || !LittleFS.exists(path)) {
            g->drawRect(x, y, maxW, maxH, TFT_LIGHTGREY);
            return;
        }
        File f = LittleFS.open(path, "rb");
        if (!f) { g->drawRect(x, y, maxW, maxH, TFT_LIGHTGREY); return; }

        uint8_t sig[2]; f.read(sig, 2);
        if (sig[0]!='B' || sig[1]!='M') { f.close(); return; }
        readU32LE(f); readU32LE(f);
        uint32_t dataOff = readU32LE(f);
        uint32_t dibSize = readU32LE(f);
        int32_t bmpW=0, bmpH=0;
        uint16_t bpp=0; uint32_t comp=0;
        if (dibSize >= 12) {
            bmpW = (int32_t)readU32LE(f); bmpH = (int32_t)readU32LE(f);
            readU16LE(f); bpp = readU16LE(f);
            if (dibSize >= 16) comp = readU32LE(f);
        }
        if (bpp != 24 || comp != 0 || bmpW <= 0) { f.close(); g->drawRect(x,y,maxW,maxH,TFT_LIGHTGREY); return; }
        int32_t imgW = bmpW, imgH = (bmpH > 0) ? bmpH : -bmpH;
        bool topDown = (bmpH < 0);
        int rowSize = (imgW * 3 + 3) & ~3;
        int offX = x + (maxW - imgW) / 2;
        int offY = y + (maxH - imgH) / 2;

        uint8_t* rowBuf = new uint8_t[rowSize];
        if (!rowBuf) { f.close(); return; }
        for (int32_t row = 0; row < imgH; row++) {
            int32_t srcRow = topDown ? row : (imgH - 1 - row);
            f.seek(dataOff + srcRow * rowSize);
            f.read(rowBuf, rowSize);
            for (int32_t col = 0; col < imgW; col++) {
                int px = offX + col, py = offY + row;
                if (px < 0 || px >= W || py < 0 || py >= H) continue;
                g->drawPixel(px, py, rgb565(rowBuf[col*3+2], rowBuf[col*3+1], rowBuf[col*3]));
            }
        }
        delete[] rowBuf;
        f.close();
    }

    // ========== Drawing helpers (on canvas) ==========
    String formatStartTime(const String& iso) {
        if (iso.length() < 16) return iso;
        int mo = iso.substring(5,7).toInt(), d = iso.substring(8,10).toInt();
        int h = iso.substring(11,13).toInt(), mi = iso.substring(14,16).toInt();
        h += 8; if (h >= 24) { h -= 24; d += 1; }
        char buf[18]; snprintf(buf, sizeof(buf), "%02d/%02d %02d:%02d", mo, d, h, mi);
        return String(buf);
    }

    void drawStatusBadge(LGFX_Sprite* g, MatchStatus st, int y) {
        const char* label = ""; uint16_t bg = TFT_BLACK;
        switch (st) {
            case STATUS_UPCOMING: label="UPCOMING"; bg=TFT_NAVY; break;
            case STATUS_LIVE:     label=" LIVE ";   bg=TFT_DARKGREEN; break;
            case STATUS_HALF_TIME:label="HALFTIME"; bg=TFT_OLIVE; break;
            case STATUS_FULL_TIME:label="FULLTIME"; bg=TFT_MAROON; break;
            case STATUS_FINISHED: label="FINISHED"; bg=TFT_RED; break;
            default: break;
        }
        if (label[0] && g) {
            g->setTextSize(1);
            int tw = g->textWidth(label);
            int bx = (W - tw) / 2 - 4;
            g->fillRoundRect(bx, y, tw + 8, 13, 3, bg);
            g->setTextColor(TFT_WHITE, bg);
            g->setCursor((W - tw) / 2, y + 2);
            g->print(label);
        }
    }

    void drawDivider(LGFX_Sprite* g, int y, uint16_t color) {
        if (g) g->drawFastHLine(10, y, W - 20, color);
    }

public:
    MatchDisplay() : _cacheLoaded(false), _canvas(nullptr) {}

    void begin() {
        M5.Display.setRotation(0);
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        // Create off-screen buffer in PSRAM
        if (!_canvas) {
            _canvas = new LGFX_Sprite(&M5.Display);
            if (_canvas) {
                _canvas->setPsram(true);
                _canvas->createSprite(W, H);
            }
        }
        loadTeamsCache();
        _cacheLoaded = true;
    }

    void wakeUp() { M5.Display.setBrightness(DISPLAY_BRIGHTNESS); }
    void drawSleepScreen() { M5.Display.fillScreen(TFT_BLACK); M5.Display.setBrightness(0); }

    // ========== Simple screens (direct display, one-shot) ==========
    void showMessage(const String& msg, unsigned long ms) {
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.setTextSize(2);
        int tw = M5.Display.textWidth(msg.c_str());
        M5.Display.setCursor((W-tw)/2, H/2-16);
        M5.Display.print(msg);
        (void)ms;
    }

    void showOffline() {
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_RED, TFT_BLACK);
        M5.Display.setTextSize(1);
        const char* m = "WiFi Offline";
        int tw = M5.Display.textWidth(m);
        M5.Display.setCursor((W-tw)/2, H/2-8);
        M5.Display.print(m);
    }

    void showNoMatch() {
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
        M5.Display.setTextSize(2);
        const char* m = "No Match";
        int tw = M5.Display.textWidth(m);
        M5.Display.setCursor((W-tw)/2, H/2-16);
        M5.Display.print(m);
    }

    void showAPConfigScreen(const String& ssid, const String& ip) {
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(TFT_GOLD, TFT_BLACK);
        const char* t = "WorldCupLive-ESP";
        int tw = M5.Display.textWidth(t);
        M5.Display.setCursor((W-tw)/2, 8); M5.Display.print(t);
        M5.Display.drawFastHLine(10, 24, W-20, TFT_NAVY);
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.setCursor(8, 38); M5.Display.print("WiFi Setup");
        M5.Display.setTextColor(TFT_SILVER, TFT_BLACK);
        M5.Display.setCursor(8, 58); M5.Display.print("Network:");
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.setCursor(8, 72); M5.Display.print(ssid);
        M5.Display.setTextColor(TFT_SILVER, TFT_BLACK);
        M5.Display.setCursor(8, 92); M5.Display.print("Portal:");
        M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
        M5.Display.setCursor(8, 106); M5.Display.print("http://"); M5.Display.print(ip);
        M5.Display.drawFastHLine(10, 126, W-20, TFT_NAVY);
        M5.Display.setTextColor(TFT_DARKGREY, TFT_BLACK);
        M5.Display.setCursor(6, 138); M5.Display.print("1. Connect phone to this AP");
        M5.Display.setCursor(6, 154); M5.Display.print("2. Open the portal URL");
        M5.Display.setCursor(6, 170); M5.Display.print("3. Enter your WiFi & save");
    }

    // ========== Goal alert ==========
    void showGoalAlert(bool isHome) {
        if (!_canvas) return;
        LGFX_Sprite* g = _canvas;
        int origBright = M5.Display.getBrightness();
        for (int flash = 0; flash < 5; flash++) {
            // Brightness pulse (simulates vibration)
            M5.Display.setBrightness(flash % 2 ? 160 : 60);
            g->fillScreen(flash % 2 ? TFT_DARKGREEN : TFT_BLACK);
            g->setTextColor(TFT_GOLD, flash % 2 ? TFT_DARKGREEN : TFT_BLACK);
            g->setTextSize(3);
            const char* m = "GOAL!";
            int tw = g->textWidth(m);
            g->setCursor((W-tw)/2, H/2-28);
            g->print(m);
            g->setTextSize(1);
            g->setTextColor(TFT_WHITE, flash % 2 ? TFT_DARKGREEN : TFT_BLACK);
            const char* s = isHome ? "(HOME)" : "(AWAY)";
            int sw2 = g->textWidth(s);
            g->setCursor((W-sw2)/2, H/2+8);
            g->print(s);
            _canvas->pushSprite(0, 0);
            delay(120);
        }
        // Restore brightness
        M5.Display.setBrightness(origBright);
        // Final static alert
        g->fillScreen(TFT_BLACK);
        g->setTextColor(TFT_GOLD, TFT_BLACK);
        g->setTextSize(3);
        int tw = g->textWidth("GOAL!");
        g->setCursor((W-tw)/2, H/2-28); g->print("GOAL!");
        g->setTextSize(1);
        g->setTextColor(TFT_WHITE, TFT_BLACK);
        const char* s = isHome ? "(HOME)" : "(AWAY)";
        int sw2 = g->textWidth(s);
        g->setCursor((W-sw2)/2, H/2+8); g->print(s);
        _canvas->pushSprite(0, 0);
    }

    // ========== Boot Animation ==========
    void showBootFrameAnimated(int frame, int total) {
        if (!_canvas) return;
        LGFX_Sprite* g = _canvas;
        float t, ease;
        int cx = W / 2;
        int fieldTop = H - 55;

        g->fillScreen(TFT_BLACK);

        // === Phase 0 (frame 0): Dark FIFA text ===
        if (frame == 0) {
            g->setTextSize(2);
            g->setTextColor(TFT_DARKGREY, TFT_BLACK);
            int tw = g->textWidth("FIFA");
            g->setCursor((W-tw)/2, H/2-12); g->print("FIFA");
        }

        // === Phase 1 (1-10): Ball bounce in ===
        if (frame >= 1 && frame <= 10) {
            t = (frame - 1) / 10.0f;
            // Green field
            g->fillRect(0, fieldTop, W, 55, TFT_DARKGREEN);
            g->drawFastHLine(0, fieldTop, W, TFT_GREEN);
            g->drawFastHLine(20, fieldTop+27, W-40, (uint16_t)0x7E00);
            g->fillCircle(cx, fieldTop+27, 20, (uint16_t)0x7E00);
            g->fillCircle(cx, fieldTop+27, 18, TFT_DARKGREEN);
            g->drawFastHLine(cx-12, fieldTop+27, 24, (uint16_t)0x7E00);

            // Ball physics
            int bx = (int)(t * 55 + 12);
            float bh;
            if (t < 0.55f)      bh = sinf(t / 0.55f * 3.14159f) * 38;
            else if (t < 0.80f) bh = sinf((t-0.55f)/0.25f*3.14159f) * 16;
            else                bh = sinf((t-0.80f)/0.20f*3.14159f) * 4;
            int by = fieldTop - (int)bh - 10;

            // Shadow
            int shy = fieldTop + 3 + (int)((1.0f - bh/38.0f) * 4);
            g->fillEllipse(bx, shy, 8, 3, TFT_BLACK);

            // Ball
            g->fillCircle(bx, by, 9, TFT_WHITE);
            g->fillCircle(bx, by, 7, TFT_BLACK);
            float ang = t * 9.42f;
            for (int p = 0; p < 3; p++) {
                float a = ang + p * 2.094f;
                int px = bx + (int)(cosf(a)*3.5f);
                int py = by + (int)(sinf(a)*3.5f);
                g->drawPixel(px, py, TFT_WHITE);
            }

            // FIFA text appears near end
            if (frame >= 7) {
                float ft = (frame - 7) / 4.0f;
                int a = (int)(ft * 80);
                g->setTextSize(2);
                g->setTextColor(g->color565(a, a*215/255, 0), TFT_BLACK);
                g->setCursor((W-g->textWidth("FIFA"))/2, 5);
                g->print("FIFA");
            }
        }

        // === Phase 2 (11-20): Trophy rises ===
        if (frame >= 11 && frame <= 20) {
            t = (frame - 11) / 10.0f;
            ease = t < 0.5f ? 2*t*t : -1+(4-2*t)*t;

            // Field stays
            g->fillRect(0, fieldTop, W, 55, TFT_DARKGREEN);
            g->drawFastHLine(0, fieldTop, W, TFT_GREEN);

            int ty = (int)(fieldTop + 30 - ease * 120);
            int bw = (int)(22 + ease * 6);

            // Glow under trophy
            g->fillCircle(cx, ty+35, (int)(12+ease*18), (uint16_t)0x4228);

            // Platform
            g->fillRoundRect(cx-bw, ty+38, bw*2, 8, 3, TFT_GOLD);
            g->fillRoundRect(cx-bw+4, ty+34, bw*2-8, 4, 2, (uint16_t)0xCD00);

            // Stem
            g->fillRect(cx-4, ty+16, 8, 18, TFT_GOLD);

            // Cup bowl
            g->fillTriangle(cx-13, ty+16, cx+13, ty+16, cx, ty-10, TFT_GOLD);
            g->fillTriangle(cx-7, ty+8, cx+7, ty+8, cx, ty, TFT_BLACK);

            // Handles
            g->drawArc(cx-13, ty+26, 7, 7, 90, 270, TFT_GOLD);
            g->drawArc(cx+13, ty+26, 7, 7, 270, 90, TFT_GOLD);

            // FIFA text staying
            g->setTextSize(2);
            g->setTextColor(TFT_GOLD, TFT_BLACK);
            g->setCursor((W-g->textWidth("FIFA"))/2, 5); g->print("FIFA");

            // Sparkles
            if (frame >= 14) {
                for (int s = 0; s < 5; s++) {
                    float sa = frame * 0.6f + s * 1.256f;
                    float rad = 16 + ease * 12 + sinf(frame*1.5f+s)*4;
                    int sx = cx + (int)(cosf(sa) * rad);
                    int sy = ty + 10 + (int)(sinf(sa) * rad);
                    int bright = 100 + (int)(155 * (0.5f+0.5f*sinf(frame*2.0f+s)));
                    if (bright > 255) bright = 255;
                    g->drawPixel(sx, sy, g->color565(bright, bright/2, 0));
                }
            }
        }

        // === Phase 3 (21-26): 2026 revealed ===
        if (frame >= 21 && frame <= 26) {
            t = (frame - 21) / 6.0f;
            int a = (int)(t * 255); if (a>255) a=255;

            // Field
            g->fillRect(0, fieldTop, W, 55, TFT_DARKGREEN);
            g->drawFastHLine(0, fieldTop, W, TFT_GREEN);

            // Settled ball
            g->fillCircle(cx, fieldTop-22, 9, TFT_WHITE);
            g->fillCircle(cx, fieldTop-22, 7, TFT_BLACK);
            g->fillCircle(cx, fieldTop-22, 3, TFT_WHITE);

            // Trophy settled
            int ty = fieldTop - 95;
            g->fillRoundRect(cx-26, ty+38, 52, 8, 3, TFT_GOLD);
            g->fillRect(cx-4, ty+16, 8, 18, TFT_GOLD);
            g->fillTriangle(cx-13, ty+16, cx+13, ty+16, cx, ty-10, TFT_GOLD);
            g->fillTriangle(cx-7, ty+8, cx+7, ty+8, cx, ty, TFT_BLACK);

            // FIFA text
            g->setTextSize(2);
            g->setTextColor(TFT_GOLD, TFT_BLACK);
            g->setCursor((W-g->textWidth("FIFA"))/2, 5); g->print("FIFA");

            // 2026 zooming up
            int sc = t < 0.4f ? 1 : t < 0.7f ? 2 : 3;
            g->setTextSize(sc);
            g->setTextColor(g->color565(a, a*215/255, 0), TFT_BLACK);
            int tw2 = g->textWidth("2026");
            g->setCursor((W-tw2)/2, 36); g->print("2026");
        }

        // === Phase 4 (27-35): Final polish ===
        if (frame >= 27) {
            t = (frame - 27) / 9.0f;
            int a = (int)(t * 255); if (a>255) a=255;

            // Field
            g->fillRect(0, fieldTop, W, 55, TFT_DARKGREEN);
            g->drawFastHLine(0, fieldTop, W, TFT_GREEN);

            // Ball
            g->fillCircle(cx, fieldTop-22, 9, TFT_WHITE);
            g->fillCircle(cx, fieldTop-22, 7, TFT_BLACK);
            g->fillCircle(cx, fieldTop-22, 3, TFT_WHITE);

            // Trophy
            int ty = fieldTop - 95;
            g->fillRoundRect(cx-26, ty+38, 52, 8, 3, TFT_GOLD);
            g->fillRect(cx-4, ty+16, 8, 18, TFT_GOLD);
            g->fillTriangle(cx-13, ty+16, cx+13, ty+16, cx, ty-10, TFT_GOLD);
            g->fillTriangle(cx-7, ty+8, cx+7, ty+8, cx, ty, TFT_BLACK);

            // Title fading in
            uint16_t gold = g->color565(a, a*215/255, 0);
            g->setTextSize(2);
            g->setTextColor(gold, TFT_BLACK);
            int tw = g->textWidth("WorldCup");
            g->setCursor((W-tw)/2, 2); g->print("WorldCup");
            g->setTextSize(1);
            g->setCursor((W-g->textWidth("Live"))/2, 24); g->print("Live");

            // 2026
            g->setTextSize(3);
            g->setCursor((W-g->textWidth("2026"))/2, 36); g->print("2026");

            // Version
            g->setTextSize(1);
            g->setTextColor(g->color565(a/3, a/3, a/3), TFT_BLACK);
            g->setCursor((W-g->textWidth("v" FIRMWARE_VERSION))/2, ty+52);
            g->print("v" FIRMWARE_VERSION);
        }

        _canvas->pushSprite(0, 0);
    }

    // ========== Match Display (double-buffered for zero flicker) ==========
    void showMatch(const MatchData& match, int index, int total) {
        if (!_canvas) return;
        _canvas->fillScreen(TFT_BLACK);
        drawMatchContent(_canvas, match, index, total);
        _canvas->pushSprite(0, 0);
    }

private:
    // Shared drawing logic: works on any LGFX_Sprite (canvas or display)

    // Extract minute from scorer string like "Yasser Ibrahim 15""
    static int extractMinute(const String& scorer) {
        int lastQuote = scorer.lastIndexOf("'");
        if (lastQuote < 0) return 999;
        int start = lastQuote - 1;
        while (start >= 0 && isDigit(scorer[start])) start--;
        start++;
        if (start < lastQuote) {
            return scorer.substring(start, lastQuote).toInt();
        }
        return 999;
    }

    void drawMatchContent(LGFX_Sprite* g, const MatchData& match, int index, int total) {
        g->setTextWrap(false);

        String homeDisp = getDisplayName(match.homeTeam);
        String awayDisp = getDisplayName(match.awayTeam);
        String homeFlag = findFlagPath(match.homeTeam);
        String awayFlag = findFlagPath(match.awayTeam);
        MatchStatus st = parseMatchStatus(match.status);

        // Top bar: Stage + counter
        g->setTextSize(1);
        g->setTextColor(TFT_SILVER, TFT_BLACK);
        String stageStr = match.stage.length()>0 ? match.stage : match.groupName;
        g->setCursor(6, 3); g->print(stageStr);

        char counter[12];
        snprintf(counter, sizeof(counter), "%d/%d", index+1, total);
        g->setTextColor(TFT_DARKGREY, TFT_BLACK);
        int cw = g->textWidth(counter);
        g->setCursor(W - cw - 6, 3); g->print(counter);

        drawDivider(g, 13, TFT_NAVY);
        drawStatusBadge(g, st, 18);

        // Flags + Names
        const int flagW = 40, flagH = 30;
        const int flagY = 38;
        int homeX = 10, awayX = W - flagW - 10;

        drawFlag(g, homeFlag, homeX, flagY, flagW, flagH);
        drawFlag(g, awayFlag, awayX, flagY, flagW, flagH);

        g->setTextColor(TFT_WHITE, TFT_BLACK);
        g->setTextSize(1);

        String hShort = homeDisp;
        if (g->textWidth(hShort.c_str()) > 50) {
            while (hShort.length()>3 && g->textWidth((hShort+".").c_str())>50)
                hShort = hShort.substring(0, hShort.length()-1);
            hShort += ".";
        }
        int hw = g->textWidth(hShort.c_str());
        g->setCursor(homeX + (flagW-hw)/2, flagY+flagH+2); g->print(hShort);

        String aShort = awayDisp;
        if (g->textWidth(aShort.c_str()) > 50) {
            while (aShort.length()>3 && g->textWidth((aShort+".").c_str())>50)
                aShort = aShort.substring(0, aShort.length()-1);
            aShort += ".";
        }
        int aw = g->textWidth(aShort.c_str());
        g->setCursor(awayX + (flagW-aw)/2, flagY+flagH+2); g->print(aShort);

        g->setTextColor(TFT_DARKGREY, TFT_BLACK);
        g->setCursor(W/2-10, flagY+flagH/2-4); g->print("vs");

        // Score / Time
        int scoreY = flagY + flagH + 22;

        if (st == STATUS_UPCOMING || st == STATUS_UNKNOWN) {
            g->setTextColor(TFT_CYAN, TFT_BLACK);
            g->setTextSize(2);
            String tStr = formatStartTime(match.startTime);
            int tw2 = g->textWidth(tStr.c_str());
            g->setCursor((W-tw2)/2, scoreY); g->print(tStr);
            g->setTextSize(1);
            g->setTextColor(TFT_SILVER, TFT_BLACK);
            g->setCursor((W-g->textWidth("CST"))/2, scoreY+22); g->print("CST");
        } else {
            char sb[16];
            snprintf(sb, sizeof(sb), "%d - %d", match.homeScore, match.awayScore);
            int ts = (strlen(sb) <= 5) ? 3 : 2;
            g->setTextSize(ts);
            g->setTextColor(TFT_WHITE, TFT_BLACK);
            int sw2 = g->textWidth(sb);
            g->setCursor((W-sw2)/2, scoreY); g->print(sb);

            if (match.timeElapsed.length()>0 && match.timeElapsed!="null") {
                g->setTextSize(1);
                if (match.timeElapsed == "live") {
                    g->setTextColor(TFT_GREEN, TFT_BLACK);
                    int tew = g->textWidth("LIVE");
                    g->setCursor((W-tew)/2, scoreY+30); g->print("LIVE");
                } else if (match.timeElapsed == "HT") {
                    g->setTextColor(TFT_YELLOW, TFT_BLACK);
                    int tew = g->textWidth("HALF TIME");
                    g->setCursor((W-tew)/2, scoreY+30); g->print("HALF TIME");
                } else {
                    g->setTextColor(TFT_GREEN, TFT_BLACK);
                    int tew = g->textWidth(match.timeElapsed.c_str())+6;
                    g->setCursor((W-tew)/2, scoreY+30);
                    g->print(match.timeElapsed); g->print("'");
                }
            }
        }

        int divY = scoreY + 48;
        drawDivider(g, divY, TFT_NAVY);

        int sy = divY + 6;
        g->setTextSize(1);
        g->setTextColor(TFT_GOLD, TFT_BLACK);

        // Merge home & away scorers, sort by minute for chronological order
        struct ScorerEntry { String text; int minute; bool isHome; };
        std::vector<ScorerEntry> allScorers;

        auto parseScorerList = [](const String& raw, bool isHome, std::vector<ScorerEntry>& out) {
            if (raw.length() == 0 || raw == "null") return;
            String s = raw;
            while (s.length() > 0) {
                int comma = s.indexOf(",");
                String item;
                if (comma >= 0) { item = s.substring(0, comma); s = s.substring(comma + 1); }
                else { item = s; s = ""; }
                item.trim();
                if (item.length() == 0) continue;
                out.push_back({item, extractMinute(item), isHome});
            }
        };

        parseScorerList(match.homeScorers, true, allScorers);
        parseScorerList(match.awayScorers, false, allScorers);

        std::sort(allScorers.begin(), allScorers.end(),
            [](const ScorerEntry& a, const ScorerEntry& b) { return a.minute < b.minute; });

        int maxW = W - 12;
        for (const auto& sc : allScorers) {
            const char* prefix = sc.isHome ? "H" : "A";
            String line = String(prefix) + ": " + sc.text;
            while (line.length() > 0 && g->textWidth(line.c_str()) > maxW) {
                line = line.substring(0, line.length() - 1);
            }
            g->setCursor(6, sy); g->print(line);
            sy += 14;
        }

        if (total > 1) {
            g->setTextColor(TFT_DARKGREY, TFT_BLACK);
            g->setTextSize(1);
            const char* hint = "Hold A: switch match";
            int hw2 = g->textWidth(hint);
            g->setCursor((W-hw2)/2, H-12); g->print(hint);
        }
    }
};

#endif
