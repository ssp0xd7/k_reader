#pragma once
#include <M5Unified.h>

namespace config {
// StopWatch C152, with the display facing the user.
inline m5::Button_Class& leftButton() { return M5.BtnA; }   // GPIO 2, KEYA
inline m5::Button_Class& rightButton() { return M5.BtnB; }  // GPIO 1, KEYB

// CO5300 exposes a 468-pixel square around the 466-pixel visible circle.
constexpr int screen = 468;
constexpr int center = screen / 2;
constexpr uint32_t bootMs = 5000;
constexpr uint32_t holdMs = 400;
constexpr uint32_t settingsIdleMs = 3000;
constexpr int swipeThreshold = 52;
constexpr int tapSlop = 16;
constexpr int settingsStartY = 115;
constexpr int sliderLeft = 105;
constexpr int sliderRight = 361;
constexpr int brightnessY = 189;
constexpr int volumeY = 302;
constexpr int sliderHitHeight = 29;
constexpr uint8_t minBrightness = 16;
constexpr uint8_t defaultBrightness = 145;
constexpr uint8_t defaultVolume = 105;
constexpr uint32_t sampleRate = 16000;
constexpr size_t maxSamples = 15 * sampleRate;
constexpr size_t chunkSamples = 640;
constexpr uint32_t vibrationMs = 60;
constexpr uint8_t vibrationLevel = 200;
}
