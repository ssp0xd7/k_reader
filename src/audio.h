#pragma once
#include "config.h"
#include "content.h"
#include <atomic>

enum class AudioState { Idle, Demo, Replay, Recording };
enum class AudioError { None, NoRecording, Unavailable };

class Audio {
public:
    void begin();
    void update(uint32_t now);
    AudioError demo(const ContentItem& item);
    AudioError replay();
    AudioError startRecording(uint32_t now);
    void stopRecording(uint32_t now);
    void changeItem();
    AudioError takeError();

    AudioState state() const { return current; }
    uint32_t recordingMs() const {
        return completed.load(std::memory_order_relaxed) * 1000 / config::sampleRate;
    }

private:
    static void captured(void* arg, void* buffer, size_t count);
    AudioError play(const int16_t* samples, size_t count, AudioState mode);
    void pulse(uint32_t now);

    AudioState current = AudioState::Idle;
    AudioError error = AudioError::None;
    int16_t* recording = nullptr;
    size_t submitted = 0;
    std::atomic<size_t> completed{0};
    bool micRunning = false;
    bool draining = false;
    uint32_t drainStarted = 0;
    bool vibrating = false;
    uint32_t pulseStarted = 0;
};
