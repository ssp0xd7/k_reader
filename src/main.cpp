#include "audio.h"
#include "input.h"
#include "settings.h"
#include "ui.h"
#include <algorithm>

namespace {
Audio audio;
Input input;
Settings settings;
Ui ui;

bool ready = false;
bool instructions = true;
bool meaning = false;
bool settingsOpen = false;
bool dirty = true;
uint32_t bootStarted = 0;
uint32_t lastTouch = 0;
uint32_t hintStarted = 0;
const char* hint = nullptr;
AudioState shownAudio = AudioState::Idle;
uint32_t shownTenths = 0;

void showError(AudioError error, uint32_t now) {
    if (error == AudioError::None) return;
    hint = error == AudioError::NoRecording ? "还没有录音，长按右键录音" : "音频暂不可用";
    hintStarted = now;
    dirty = true;
}

void closeSettings() {
    if (!settingsOpen) return;
    settings.saveLevels();
    settingsOpen = false;
    dirty = true;
}

void adjustSlider(const InputEvents& event) {
    const int offset = std::clamp(event.sliderX, config::sliderLeft, config::sliderRight)
                       - config::sliderLeft;
    constexpr int width = config::sliderRight - config::sliderLeft;
    if (event.slider == Slider::Brightness) {
        const uint8_t value = config::minBrightness +
                              offset * (255 - config::minBrightness) / width;
        if (settings.brightness == value) return;
        settings.brightness = value;
        M5.Display.setBrightness(value);
    } else if (event.slider == Slider::Volume) {
        const uint8_t value = offset * 255 / width;
        if (settings.volume == value) return;
        settings.volume = value;
        M5.Speaker.setVolume(value);
    } else {
        return;
    }
    dirty = true;
}

void handle(const InputEvents& event, uint32_t now) {
    if (event.recordStart) {
        closeSettings();
        hint = nullptr;
        showError(audio.startRecording(now), now);
    }
    if (event.recordStop) audio.stopRecording(now);

    if (settingsOpen) {
        if (event.touching) lastTouch = now;
        adjustSlider(event);
        if (event.gesture == Gesture::CloseSettings ||
            (!event.touching && now - lastTouch >= config::settingsIdleMs))
            closeSettings();
    }

    if (audio.state() == AudioState::Recording) return;
    switch (event.gesture) {
        case Gesture::Tap:
            meaning = !meaning;
            dirty = true;
            break;
        case Gesture::Next:
        case Gesture::Previous: {
            const size_t count = contentCount();
            const size_t step = event.gesture == Gesture::Next ? 1 : count - 1;
            audio.changeItem();
            settings.saveIndex((settings.index + step) % count);
            meaning = false;
            hint = nullptr;
            dirty = true;
            break;
        }
        case Gesture::OpenSettings:
            settingsOpen = true;
            lastTouch = now;
            dirty = true;
            break;
        default:
            break;
    }

    if (event.demo || event.replay) {
        closeSettings();
        if (hint) {
            hint = nullptr;
            dirty = true;
        }
        showError(event.demo ? audio.demo(contentAt(settings.index)) : audio.replay(), now);
    }
}
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    if (M5.getBoard() != m5::board_t::board_M5StopWatch) {
        Serial.printf("StopWatch detection failed, board=%d\n", int(M5.getBoard()));
        return;
    }
    M5.Display.setRotation(0);
    settings.begin(contentCount());
    M5.Display.setBrightness(settings.brightness);
    M5.Speaker.setVolume(settings.volume);
    if (!psramFound() || !ui.begin()) {
        Serial.println("StopWatch PSRAM framebuffer initialization failed");
        M5.Display.setTextFont(2);
        M5.Display.drawCentreString("PSRAM framebuffer unavailable", 233, 220, 2);
        return;
    }

    audio.begin();
    ui.instructions();
    bootStarted = millis();
    ready = true;
}

void loop() {
    if (!ready) {
        delay(20);
        return;
    }
    M5.update();
    const uint32_t now = millis();
    const auto event = input.poll(now, settingsOpen);
    if (instructions) {
        if (now - bootStarted < config::bootMs) {
            delay(5);
            return;
        }
        instructions = false;
    } else {
        handle(event, now);
    }
    audio.update(now);
    showError(audio.takeError(), now);

    if (hint && now - hintStarted >= 2200) {
        hint = nullptr;
        dirty = true;
    }
    const auto state = audio.state();
    const auto tenths = audio.recordingMs() / 100;
    if (dirty || state != shownAudio ||
        (state == AudioState::Recording && tenths != shownTenths)) {
        ui.render(settings, audio, meaning, settingsOpen, hint);
        shownAudio = state;
        shownTenths = tenths;
        dirty = false;
    }
    delay(5);
}
