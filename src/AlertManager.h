#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include <M5Unified.h>
#include "Config.h"

// M5StickS3 has no vibration motor. Brightness pulse is in MatchDisplay::showGoalAlert.
class AlertManager {
public:
    void begin() {}

    void goalAlert(class AudioManager& audio) {
        audio.playGoalShort();
    }

    void fullTimeAlert(class AudioManager& audio) {
        audio.playFullTime();
    }

    void update() {}
};

#endif
