#include "settings.h"
#include <algorithm>

void Settings::begin(size_t itemCount) {
    opened = preferences.begin("k-reader", false);
    if (!opened) return;
    index = preferences.getUInt("index", 0) % itemCount;
    brightness = std::max(config::minBrightness, preferences.getUChar("bright", brightness));
    volume = preferences.getUChar("volume", volume);
}

void Settings::saveIndex(size_t value) {
    if (index == value) return;
    index = value;
    if (opened) preferences.putUInt("index", index);
}

void Settings::saveLevels() {
    if (!opened) return;
    if (brightness != preferences.getUChar("bright", config::defaultBrightness))
        preferences.putUChar("bright", brightness);
    if (volume != preferences.getUChar("volume", config::defaultVolume))
        preferences.putUChar("volume", volume);
}
