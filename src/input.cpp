#include "input.h"
#include <algorithm>
#include <cstdlib>

InputEvents Input::poll(uint32_t now, bool settingsOpen) {
    InputEvents event;
    const bool left = config::leftButton().isPressed();
    const bool right = config::rightButton().isPressed();
    event.demo = leftDown && !left;
    leftDown = left;

    if (right && !rightDown) {
        rightSince = now;
        rightHeld = false;
    }
    if (right && !rightHeld && now - rightSince >= config::holdMs) {
        rightHeld = true;
        event.recordStart = true;
    }
    if (!right && rightDown) {
        event.recordStop = rightHeld;
        event.replay = !rightHeld;
    }
    rightDown = right;

    const bool pressed = M5.Touch.getCount() && M5.Touch.getDetail().isPressed();
    if (pressed) {
        const auto& point = M5.Touch.getDetail();
        lastX = point.x;
        lastY = point.y;
        if (!touchDown) {
            startX = lastX;
            startY = lastY;
            maxMovement = 0;
            touchInSettings = settingsOpen;
            activeSlider = Slider::None;
            if (settingsOpen && startX >= config::sliderLeft - 26 &&
                startX <= config::sliderRight + 26) {
                if (std::abs(startY - config::brightnessY) <= config::sliderHitHeight)
                    activeSlider = Slider::Brightness;
                if (std::abs(startY - config::volumeY) <= config::sliderHitHeight)
                    activeSlider = Slider::Volume;
            }
        }
        maxMovement = std::max({maxMovement, std::abs(lastX - startX),
                                std::abs(lastY - startY)});
        if (settingsOpen) {
            event.slider = activeSlider;
            event.sliderX = lastX;
        }
    } else if (touchDown && touchInSettings == settingsOpen) {
        const int dx = lastX - startX;
        const int dy = lastY - startY;
        if (settingsOpen) {
            if (dy <= -config::swipeThreshold && -dy > std::abs(dx))
                event.gesture = Gesture::CloseSettings;
        } else if (dy >= config::swipeThreshold && dy > std::abs(dx) &&
                   startY <= config::settingsStartY) {
            event.gesture = Gesture::OpenSettings;
        } else if (std::abs(dx) >= config::swipeThreshold && std::abs(dx) > std::abs(dy)) {
            event.gesture = dx < 0 ? Gesture::Next : Gesture::Previous;
        } else if (maxMovement <= config::tapSlop) {
            event.gesture = Gesture::Tap;
        }
    }
    touchDown = pressed;
    event.touching = pressed;
    return event;
}
