#ifndef CONFIG_H
#define CONFIG_H

// ============== WorldCupLive-ESP Configuration ==============
#define FIRMWARE_VERSION    "1.2.0"
#define DEVICE_NAME         "WorldCupLive-ESP"

// ============== Screen Parameters (M5StickS3 ST7789) ==============
#define SCREEN_WIDTH        135
#define SCREEN_HEIGHT       240
#define FLAG_WIDTH          40
#define FLAG_HEIGHT         30

// ============== Network Parameters ==============
#define API_ENDPOINT        "https://worldcup.scsagent.club/api/games/current"
#define POLL_INTERVAL_MS    15000   // 15 seconds
#define HTTP_TIMEOUT_MS     10000

// ============== System Parameters ==============
#define WIFI_CONNECT_ATTEMPTS 40
#define SLEEP_TIMEOUT_MS    90000   // 90 seconds idle -> sleep
#define BOOT_ANIM_FRAMES    16
#define BOOT_ANIM_FRAME_MS  120     // ~1.9s total boot animation
#define DISPLAY_BRIGHTNESS  80
#define BUTTON_LONG_MS      1000    // long-press threshold

// ============== File Paths ==============
#define PATH_FLAGS          "/flags/"
#define PATH_BOOT           "/boot/"
#define PATH_AUDIO          "/audio/"
#define PATH_TEAMS_JSON     "/teams.json"
#define PATH_CONFIG_JSON    "/config.json"

// ============== JSON Buffer Sizes ==============
#define JSON_CONFIG_SIZE    512
#define JSON_API_SIZE       8192

// ============== Application States ==============
enum AppState {
    STATE_BOOT,
    STATE_WIFI_CONNECT,
    STATE_AP_CONFIG,
    STATE_FETCH_MATCH,
    STATE_MAIN_DISPLAY,
    STATE_SLEEP,
    STATE_MENU
};

// ============== Match Status ==============
enum MatchStatus {
    STATUS_UNKNOWN,
    STATUS_UPCOMING,
    STATUS_LIVE,
    STATUS_HALF_TIME,
    STATUS_FULL_TIME,
    STATUS_FINISHED
};

// ============== Shared Utilities ==============
inline MatchStatus parseMatchStatus(const String& s) {
    if (s == "scheduled") return STATUS_UPCOMING;
    if (s == "upcoming")  return STATUS_UPCOMING;
    if (s == "live")      return STATUS_LIVE;
    if (s == "half_time") return STATUS_HALF_TIME;
    if (s == "full_time") return STATUS_FULL_TIME;
    if (s == "finished")  return STATUS_FINISHED;
    return STATUS_UNKNOWN;
}

#endif
