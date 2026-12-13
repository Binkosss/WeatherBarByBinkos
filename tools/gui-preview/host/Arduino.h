#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

#define PROGMEM
using std::isfinite;
using std::max;
using std::min;
using String = std::string;
class __FlashStringHelper;

inline char *dtostrf(double value, signed char width, unsigned char precision, char *buffer)
{
    std::sprintf(buffer, "%*.*f", width, precision, value);
    return buffer;
}

extern uint32_t previewMillis;
inline uint32_t millis()
{
    return previewMillis;
}

// Czas testu nie zależy od godziny uruchomienia programu.
extern time_t previewTime;
#define time(destination) previewTime

struct PreviewSerial
{
    void print(const char *text)
    {
        fputs(text, stderr);
    }

    void print(char value)
    {
        fputc(value, stderr);
    }

    void print(int value)
    {
        fprintf(stderr, "%d", value);
    }

    void println(const char *text)
    {
        fprintf(stderr, "%s\n", text);
    }

    void println(char value)
    {
        fprintf(stderr, "%c\n", value);
    }
};

static PreviewSerial Serial;
