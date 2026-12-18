#pragma once
#include <stdint.h>

#if __has_include("WifiLocal.h")
#include "WifiLocal.h"
#else
#define MESHLAB_WIFI_PASSWORD "MeshLab-demo"
#endif

namespace Config {
constexpr uint8_t buttons[] = {36, 39, 34, 35};
constexpr uint8_t red = 13, green = 12, blue = 14;
constexpr uint8_t rgbRed = 27, rgbGreen = 26, rgbBlue = 25;
constexpr bool rgbHigh = true;
constexpr uint8_t buzzer = 4;  // Предположение по маркировке стенда.
constexpr bool soundEnabled = true;
constexpr uint8_t light = 33, pot = 32;
// Рабочие предположения. Сверить с hardware_test на обоих стендах.
constexpr bool pressedHigh = false;
constexpr bool ledHigh = true;
constexpr uint32_t debounceMs = 35;
constexpr uint32_t startLeadUs = 120000;  // Запас на доставку команды по Mesh.
constexpr uint32_t intervalMs = 1000;
constexpr uint32_t timeoutMs = 6000;

constexpr uint32_t networkTag = 0x4d4c4142;
constexpr char wifiPassword[] = MESHLAB_WIFI_PASSWORD;
constexpr uint8_t channel = 6;
constexpr uint8_t relayHops = 3;
}
