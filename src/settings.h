#pragma once
#include <Preferences.h>
#include "config.h"

class Settings {
public:
    void begin(size_t itemCount);
    void saveIndex(size_t value);
    void saveLevels();

    size_t index = 0;
    uint8_t brightness = config::defaultBrightness;
    uint8_t volume = config::defaultVolume;

private:
    Preferences preferences;
    bool opened = false;
};
