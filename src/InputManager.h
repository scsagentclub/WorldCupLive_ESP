#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include <M5Unified.h>
#include "Config.h"

// M5StickS3: BtnA=GPIO11 (Key1), BtnB=GPIO12 (Key2)
// No side/power button for user input — handled entirely by M5Unified
class InputManager {
public:
    enum ButtonEvent {
        BTN_NONE,
        BTN_A_SHORT,    // Key1 click: refresh / wake
        BTN_A_LONG,     // Key1 long press: switch match
        BTN_B_SHORT,    // Key2 click: reset score memory
        BTN_B_LONG      // Key2 long press: restart
    };

    void begin() {
        M5.BtnA.setHoldThresh(BUTTON_LONG_MS);
        M5.BtnB.setHoldThresh(BUTTON_LONG_MS);
    }

    ButtonEvent update() {
        if (M5.BtnA.wasSingleClicked()) return BTN_A_SHORT;
        if (M5.BtnA.wasReleaseFor(BUTTON_LONG_MS)) return BTN_A_LONG;
        if (M5.BtnB.wasSingleClicked()) return BTN_B_SHORT;
        if (M5.BtnB.wasReleaseFor(BUTTON_LONG_MS)) return BTN_B_LONG;
        return BTN_NONE;
    }
};

#endif
