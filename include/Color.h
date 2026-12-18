#pragma once
#include <stdint.h>

// Числа фиксированы для сетевого протокола.
enum class Color : uint8_t { Off = 0, Red = 1, Green = 2, Blue = 3 };

inline const char *colorName(Color color) {
    switch (color) {
        case Color::Red: return "RED";
        case Color::Green: return "GREEN";
        case Color::Blue: return "BLUE";
        default: return "OFF";
    }
}

// Вызывать при ненулевой маске. При совпадении приоритет у старшей кнопки.
inline Color buttonColor(uint8_t events) {
    if (events & 8) return Color::Off;
    if (events & 4) return Color::Red;
    if (events & 2) return Color::Green;
    return Color::Blue;
}
