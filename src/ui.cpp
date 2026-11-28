#include "ui.h"
#include "ipa_font.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {
using namespace config;
constexpr uint32_t background = 0x0B1218;
constexpr uint32_t surface = 0x15242D;
constexpr uint32_t divider = 0x334954;
constexpr uint32_t primary = 0xF1F7F9;
constexpr uint32_t secondary = 0xAEC0CA;
constexpr uint32_t accent = 0x61E9D5;
constexpr uint32_t red = 0xFF625C;
constexpr uint32_t green = 0x76E699;
const auto* cn = &fonts::efontCN_24;
const auto* small = &fonts::efontCN_16;

// Fit the whole glyph band inside the circle, including the line's far edge.
int chord(int y, int halfHeight) {
    const int dy = std::abs(y - center) + halfHeight;
    constexpr int radius = center - 22;
    return dy < radius ? int(2 * std::sqrt(radius * radius - dy * dy)) : 0;
}

std::vector<std::string> tokenize(const char* source) {
    std::vector<std::string> tokens;
    const auto* p = reinterpret_cast<const unsigned char*>(source);
    while (*p) {
        const auto* first = p;
        if (*p >= 0x80) {
            p += *p >= 0xf0 ? 4 : (*p >= 0xe0 ? 3 : 2);
        } else if (*p == ' ') {
            ++p;
        } else {
            while (*p && *p < 0x80 && *p != ' ') ++p;
        }
        tokens.emplace_back(reinterpret_cast<const char*>(first), p - first);
    }
    return tokens;
}

template<class Width>
std::vector<std::string> wrap(M5Canvas& canvas, const char* source, int rows, Width width) {
    std::vector<std::string> lines(1);
    for (const auto& token : tokenize(source)) {
        auto& line = lines.back();
        if (line.empty() && token == " ") continue;
        auto candidate = line + token;
        if (canvas.textWidth(candidate.c_str()) <= width(lines.size() - 1)) {
            line = std::move(candidate);
            continue;
        }
        if (line.empty() || int(lines.size()) >= rows) return {};
        if (line.back() == ' ') line.pop_back();
        if (token != " " && canvas.textWidth(token.c_str()) > width(lines.size())) return {};
        lines.emplace_back(token == " " ? "" : token);
    }
    if (lines.back().empty() && lines.size() > 1) lines.pop_back();
    if (!lines.back().empty() && lines.back().back() == ' ') lines.back().pop_back();
    return lines;
}

void cardText(M5Canvas& canvas, const char* value, int y, int rows,
              const lgfx::IFont* font, uint32_t color, int step) {
    canvas.setFont(font);
    canvas.setTextColor(color);
    const auto lines = wrap(canvas, value, rows, [](int) { return 306; });
    if (lines.empty()) {
        canvas.drawString("…", center, y);
        return;
    }
    const int top = y - (int(lines.size()) - 1) * step / 2;
    for (size_t i = 0; i < lines.size(); ++i)
        canvas.drawString(lines[i].c_str(), center, top + int(i) * step);
}
}

bool Ui::begin() {
    canvas.setColorDepth(16);
    canvas.setPsram(true);
    if (!canvas.createSprite(screen, screen)) return false;
    canvas.setTextDatum(middle_center);
    return true;
}

void Ui::clear() {
    canvas.fillScreen(background);
    canvas.drawCircle(center, center, center - 7, divider);
}

void Ui::present() {
    canvas.pushSprite(0, 0);
}

void Ui::text(const char* value, int y, const lgfx::IFont* font, uint32_t color) {
    canvas.setFont(font);
    canvas.setTextColor(color);
    canvas.drawString(value, center, y);
}

void Ui::instructions() {
    clear();
    text("跟读操作", 94, cn, accent);
    const char* lines[] = {
        "左键单击  播放示范",
        "右键长按  录音（松开结束）",
        "右键单击  回听录音",
        "点击屏幕  显示释义",
        "左滑下一条，右滑上一条",
        "顶部下滑  亮度与音量",
    };
    for (int i = 0; i < 6; ++i) text(lines[i], 150 + i * 39, cn, primary);
    present();
}

void Ui::english(const ContentItem& item) {
    const int middle = item.isWord() ? 215 : 238;
    const lgfx::IFont* choices[] = {
        &fonts::FreeSansBold24pt7b, &fonts::FreeSansBold18pt7b,
        &fonts::FreeSansBold12pt7b,
    };
    for (auto* font : choices) {
        canvas.setFont(font);
        const int height = canvas.fontHeight();
        const int step = height + 8;
        for (int rows = 1; rows <= 4; ++rows) {
            const int top = middle - (rows - 1) * step / 2;
            if (top - height / 2 < 124 || top + (rows - 1) * step + height / 2 > 350)
                continue;
            const auto lines = wrap(canvas, item.en, rows, [&](int row) {
                return chord(top + row * step, height / 2 + 3);
            });
            if (int(lines.size()) != rows) continue;
            for (int i = 0; i < rows; ++i)
                text(lines[i].c_str(), top + i * step, font, primary);
            if (item.isWord())
                text(item.phonetic, top + (rows - 1) * step + height / 2 + 28,
                     &ipaFont, accent);
            return;
        }
    }
    text("…", middle, cn, primary);
}

void Ui::card(const ContentItem& item) {
    canvas.fillRoundRect(65, 128, 336, 210, 24, surface);
    canvas.drawRoundRect(65, 128, 336, 210, 24, divider);
    if (item.isWord()) {
        const std::string meaning = std::string(item.pos) + "  " + item.zh;
        cardText(canvas, meaning.c_str(), 173, 2, cn, accent, 27);
        canvas.drawFastHLine(98, 208, 270, divider);
        cardText(canvas, item.example, 239, 2, &fonts::FreeSans12pt7b, primary, 26);
        cardText(canvas, item.exampleZh, 294, 2, cn, secondary, 27);
    } else {
        cardText(canvas, item.zh, 180, 2, cn, accent, 29);
        canvas.drawFastHLine(98, 223, 270, divider);
        cardText(canvas, item.note, 272, 3, cn, primary, 27);
    }
}

void Ui::slider(const char* label, int y, int percent) {
    char caption[40];
    snprintf(caption, sizeof(caption), "%s  %d%%", label, percent);
    text(caption, y - 38, cn, primary);
    const int width = sliderRight - sliderLeft;
    const int x = sliderLeft + width * percent / 100;
    canvas.fillRoundRect(sliderLeft, y - 4, width, 8, 4, divider);
    canvas.drawFastHLine(sliderLeft, y, x - sliderLeft + 1, accent);
    canvas.fillCircle(x, y, 13, accent);
}

void Ui::sliders(const Settings& settings) {
    text("设置", 82, cn, accent);
    slider("亮度", brightnessY,
           (settings.brightness - minBrightness) * 100 / (255 - minBrightness));
    slider("音量", volumeY, settings.volume * 100 / 255);
    text("上滑关闭", 382, small, secondary);
}

void Ui::render(const Settings& settings, const Audio& audio, bool meaning,
                bool settingsOpen, const char* hint) {
    clear();
    const auto state = audio.state();
    if (settingsOpen) {
        sliders(settings);
    } else {
        const auto& item = contentAt(settings.index);
        char index[32];
        snprintf(index, sizeof(index), "%zu / %zu", settings.index + 1, contentCount());
        text(index, 60, &fonts::FreeSans12pt7b, secondary);
        canvas.fillRoundRect(189, 84, 88, 34, 17, surface);
        text(item.isWord() ? "单词" : "句子", 101, small, accent);
        if (meaning) card(item);
        else english(item);
        const char* status = meaning ? "点击关闭释义" : "点击释义   左右滑动切换";
        uint32_t statusColor = secondary;
        char timer[32];
        if (state == AudioState::Recording) {
            const auto tenths = audio.recordingMs() / 100;
            snprintf(timer, sizeof(timer), "录音 %lu.%lu / 15 秒",
                     static_cast<unsigned long>(tenths / 10),
                     static_cast<unsigned long>(tenths % 10));
            status = timer;
            statusColor = red;
        } else if (state == AudioState::Demo || state == AudioState::Replay) {
            status = state == AudioState::Demo ? "正在播放示范" : "正在回听录音";
            statusColor = state == AudioState::Demo ? accent : green;
        } else if (hint) {
            status = hint;
            statusColor = accent;
        }
        text(status, 389, small, statusColor);
        if (state == AudioState::Demo) {
            const int x = center - canvas.textWidth(status) / 2 - 29;
            canvas.fillRect(x, 385, 6, 8, accent);
            canvas.fillTriangle(x + 4, 389, x + 12, 380, x + 12, 398, accent);
            canvas.drawArc(x + 11, 389, 8, 6, 310, 410, accent);
        }
    }
    if (state != AudioState::Idle) {
        const uint32_t color = state == AudioState::Recording ? red :
                               state == AudioState::Replay ? green : accent;
        for (int r = center - 13; r <= center - 7; ++r)
            canvas.drawCircle(center, center, r, color);
    }
    present();
}
