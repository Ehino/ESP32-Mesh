#pragma once
#include "Color.h"
#include <stdint.h>

namespace Hardware {
void begin();
uint16_t readLight();
uint16_t readPot();
void setColor(Color color);
// Биты 0..3 соответствуют новым нажатиям B1..B4.
uint8_t presses();
}
