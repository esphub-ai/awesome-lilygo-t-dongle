// SPDX-License-Identifier: MIT
// The FastLED subset used by the factory sketch: one APA102 pixel driven over two GPIOs.
#pragma once

#include <stdint.h>

struct CHSV {
    uint8_t h, s, v;
    CHSV(uint8_t hue, uint8_t sat, uint8_t val) : h(hue), s(sat), v(val) {}
};

struct CRGB {
    uint8_t r = 0, g = 0, b = 0;
    CRGB() = default;
    CRGB(const CHSV &hsv) { *this = hsv; }
    CRGB &operator=(const CHSV &hsv); // FastLED's rainbow hue mapping
};

enum ESPIChipsets { APA102 };
enum EOrder { RGB, BGR };

class CFastLED {
public:
    template <ESPIChipsets CHIPSET, uint8_t DATA_PIN, uint8_t CLOCK_PIN, EOrder ORDER>
    void addLeds(CRGB *leds, int count)
    {
        static_assert(CHIPSET == APA102, "only APA102 is implemented");
        attach(DATA_PIN, CLOCK_PIN, ORDER, leds, count);
    }
    void setBrightness(uint8_t brightness) { brightness_ = brightness; }
    void show();

private:
    void attach(uint8_t data_pin, uint8_t clock_pin, EOrder order, CRGB *leds, int count);
    void write_byte(uint8_t value);

    int data_pin_ = -1, clock_pin_ = -1;
    EOrder order_ = RGB;
    CRGB *leds_ = nullptr;
    int count_ = 0;
    uint8_t brightness_ = 255;
};

extern CFastLED FastLED;
