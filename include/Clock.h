#pragma once
#include <stdint.h>
#include "esp_timer.h"

inline uint32_t micros() { return static_cast<uint32_t>(esp_timer_get_time()); }
inline uint32_t millis() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
