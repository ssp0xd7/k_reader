#include "audio.h"
#include <algorithm>
#include <esp_heap_caps.h>

void Audio::begin() {
    recording = static_cast<int16_t*>(heap_caps_malloc(
        config::maxSamples * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    M5.Speaker.end();
    M5.Mic.end();
    M5.Mic.setSampleRate(config::sampleRate);
    M5.Mic.setBufferReleaseCallback(this, captured);
}

void Audio::captured(void* arg, void*, size_t count) {
    auto* audio = static_cast<Audio*>(arg);
    audio->completed.fetch_add(count, std::memory_order_release);
}

void Audio::pulse(uint32_t now) {
    M5.Power.setVibration(config::vibrationLevel);
    vibrating = true;
    pulseStarted = now;
}

AudioError Audio::play(const int16_t* samples, size_t count, AudioState mode) {
    if (current == AudioState::Recording) return AudioError::None;
    draining = false;
    if (current == mode) {
        M5.Speaker.end();
        current = AudioState::Idle;
        return AudioError::None;
    }
    M5.Mic.end();
    if (!M5.Speaker.begin() ||
        !M5.Speaker.playRaw(samples, count, config::sampleRate, false, 1, 0, true)) {
        M5.Speaker.end();
        current = AudioState::Idle;
        return AudioError::Unavailable;
    }
    current = mode;
    return AudioError::None;
}

AudioError Audio::demo(const ContentItem& item) {
    return play(item.samples, item.sampleCount, AudioState::Demo);
}

AudioError Audio::replay() {
    const auto count = completed.load(std::memory_order_acquire);
    if (!count) return AudioError::NoRecording;
    return play(recording, count, AudioState::Replay);
}

AudioError Audio::startRecording(uint32_t now) {
    if (!recording) return AudioError::Unavailable;
    if (current == AudioState::Recording) return AudioError::None;
    M5.Speaker.end();
    completed.store(0, std::memory_order_relaxed);
    submitted = 0;
    current = AudioState::Recording;
    pulse(now);
    return AudioError::None;
}

void Audio::stopRecording(uint32_t now) {
    if (current != AudioState::Recording) return;
    M5.Mic.end();  // Discards any unfinished chunk and joins the capture task.
    micRunning = false;
    current = AudioState::Idle;
    pulse(now);
}

void Audio::update(uint32_t now) {
    if (vibrating && now - pulseStarted >= config::vibrationMs) {
        M5.Power.setVibration(0);
        vibrating = false;
    }

    if (current == AudioState::Demo || current == AudioState::Replay) {
        if (M5.Speaker.isPlaying(0)) return;
        // The last queued samples may still be in the I2S DMA buffers.
        if (!draining) {
            drainStarted = now;
            draining = true;
        } else if (now - drainStarted >= 80) {
            M5.Speaker.end();
            current = AudioState::Idle;
            draining = false;
        }
        return;
    }
    if (current != AudioState::Recording || vibrating) return;
    if (!micRunning) {
        micRunning = M5.Mic.begin();
        if (!micRunning) {
            stopRecording(now);
            error = AudioError::Unavailable;
            return;
        }
    }
    if (completed.load(std::memory_order_acquire) >= config::maxSamples) {
        stopRecording(now);
        return;
    }

    // Queue ahead to keep the sample stream continuous, without waiting for a slot.
    while (submitted < config::maxSamples && M5.Mic.isRecording() < 2) {
        const size_t count = std::min(config::chunkSamples, config::maxSamples - submitted);
        if (!M5.Mic.record(recording + submitted, count, config::sampleRate)) break;
        submitted += count;
    }
}

void Audio::changeItem() {
    M5.Speaker.end();
    completed.store(0, std::memory_order_relaxed);
    current = AudioState::Idle;
}

AudioError Audio::takeError() {
    const auto pending = error;
    error = AudioError::None;
    return pending;
}
