#pragma once
#include "audio.h"
#include "settings.h"

class Ui {
public:
    bool begin();
    void instructions();
    void render(const Settings& settings, const Audio& audio, bool meaning,
                bool settingsOpen, const char* hint);

private:
    void clear();
    void present();
    void text(const char* value, int y, const lgfx::IFont* font, uint32_t color);
    void english(const ContentItem& item);
    void card(const ContentItem& item);
    void sliders(const Settings& settings);
    void slider(const char* label, int y, int percent);

    M5Canvas canvas{&M5.Display};
};
