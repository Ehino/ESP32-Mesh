#pragma once
#include <cassert>
#include <stdint.h>
extern int levels[40];
using gpio_num_t = int;
constexpr int GPIO_MODE_INPUT = 1, GPIO_MODE_OUTPUT = 2;
struct gpio_config_t { uint64_t pin_bit_mask; int mode; };
inline int modes[40]{};
inline int gpio_config(const gpio_config_t *pins) {
    for (int i = 0; i < 40; ++i) {
        if (pins->pin_bit_mask & (1ULL << i)) {
            assert(i < 34 || pins->mode == GPIO_MODE_INPUT);
            modes[i] = pins->mode;
        }
    }
    return 0;
}
inline int gpio_get_level(gpio_num_t pin) {
    assert(modes[pin] == GPIO_MODE_INPUT);
    return levels[pin];
}
inline int gpio_set_level(gpio_num_t pin, int state) {
    assert(modes[pin] == GPIO_MODE_OUTPUT);
    levels[pin] = state;
    return 0;
}
