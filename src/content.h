#pragma once
#include <stddef.h>
#include <stdint.h>

struct ContentItem {
    const char* en;
    const char* zh;
    const char* note;
    const char* phonetic;
    const char* pos;
    const char* example;
    const char* exampleZh;
    const int16_t* samples;
    size_t sampleCount;
    bool isWord() const { return phonetic != nullptr; }
};

size_t contentCount();
const ContentItem& contentAt(size_t index);
