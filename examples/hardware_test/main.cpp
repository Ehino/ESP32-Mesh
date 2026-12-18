#include "Clock.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include "Config.h"
#include "Hardware.h"

constexpr Color phases[] = {Color::Red, Color::Green, Color::Blue, Color::Off};

void update() {
    const uint32_t now = millis();
    static uint32_t lastPrint = 0;
    static int previous = -1;
    // По секунде на каждый цвет и на паузу.
    int phase = (now / 1000) % 4;
    if (phase != previous) {
        previous = phase;
        Hardware::setColor(phases[phase]);
        printf("LED=%s\n", colorName(phases[phase]));
    }
    uint8_t events = Hardware::presses();
    for (unsigned i = 0; i < 4; ++i)
        if (events & (1u << i)) printf("PRESS B%u\n", i + 1);
    if (now - lastPrint >= 200) {
        lastPrint = now;
        for (unsigned i = 0; i < 4; ++i)
            printf("B%u=%d ", i + 1, gpio_get_level(static_cast<gpio_num_t>(Config::buttons[i])));
        printf("light33=%u pot32=%u\n", Hardware::readLight(), Hardware::readPot());
    }
}

extern "C" void app_main() {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    Hardware::begin();
    while (true) {
        update();
        vTaskDelay(1);
    }
}
