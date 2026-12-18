#pragma once
#include <stdint.h>

namespace Volume {
// Небольшие зоны на краях хода дают стабильную тишину и максимум.
inline uint32_t gain(uint16_t adc) {
    if (adc <= 100) return 0;
    if (adc >= 4000) return 256;
    return ((adc - 100u) * 256u + 1950u) / 3900u;
}

// 256 соответствует исходной амплитуде. Ноль убирает и постоянную составляющую.
inline __attribute__((always_inline)) uint32_t scale(uint8_t sample, uint32_t level) {
    return (sample * level + 128u) >> 8;
}
}
