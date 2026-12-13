#pragma once

#include <Arduino.h>

struct Print
{
    virtual size_t write(uint8_t character) = 0;

    void print(const char *text)
    {
        while (*text)
        {
            write(*text++);
        }
    }

    void print(const String &text)
    {
        print(text.c_str());
    }

    void print(const __FlashStringHelper *text)
    {
        print(reinterpret_cast<const char *>(text));
    }
};
