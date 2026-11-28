#pragma once
#include "config.h"

enum class Gesture { None, Tap, Next, Previous, OpenSettings, CloseSettings };
enum class Slider { None, Brightness, Volume };

struct InputEvents {
    bool demo = false;
    bool recordStart = false;
    bool recordStop = false;
    bool replay = false;
    bool touching = false;
    Gesture gesture = Gesture::None;
    Slider slider = Slider::None;
    int sliderX = 0;
};

class Input {
public:
    InputEvents poll(uint32_t now, bool settingsOpen);

private:
    bool leftDown = false;
    bool rightDown = false;
    bool rightHeld = false;
    uint32_t rightSince = 0;

    bool touchDown = false;
    bool touchInSettings = false;
    int startX = 0, startY = 0;
    int lastX = 0, lastY = 0;
    int maxMovement = 0;
    Slider activeSlider = Slider::None;
};
