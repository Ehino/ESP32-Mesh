#include "Hardware.h"
#include "Config.h"
#include <cassert>
#include <cstdio>

int levels[40];
uint32_t clockMs;

int main() {
    for (auto pin : Config::buttons) levels[pin] = !Config::pressedHigh;
    levels[Config::blue] = levels[Config::rgbBlue] = 1;
    levels[Config::light] = 123;
    levels[Config::pot] = 3456;
    Hardware::begin();
    assert(levels[Config::blue] != Config::ledHigh);
    assert(levels[Config::rgbBlue] != Config::rgbHigh);
    assert(Hardware::readLight() == 123 && Hardware::readPot() == 3456);
    assert(!Hardware::presses());
    assert(levels[Config::red] != Config::ledHigh);
    const int single[] = {Config::blue, Config::green, Config::red};
    const int rgb[] = {Config::rgbBlue, Config::rgbGreen, Config::rgbRed};
    assert(buttonColor(15) == Color::Off);

    for (unsigned i = 0; i < 4; ++i) {
        auto &level = levels[Config::buttons[i]];
        for (int n = 0; n < 5; ++n) {
            level = !level;
            clockMs += 3;
            assert(Hardware::presses() == 0);
        }
        clockMs += Config::debounceMs - 1;
        assert(Hardware::presses() == 0);
        ++clockMs;
        const auto events = Hardware::presses();
        assert(events == (1u << i));
        Hardware::setColor(buttonColor(events));
        for (unsigned j = 0; j < 3; ++j) {
            assert(levels[single[j]] == ((i == j) == Config::ledHigh));
            assert(levels[rgb[j]] == ((i == j) == Config::rgbHigh));
        }
        clockMs += 2000;
        assert(Hardware::presses() == 0);
        level = !Config::pressedHigh;
        assert(Hardware::presses() == 0);
        clockMs += Config::debounceMs;
        assert(Hardware::presses() == 0);
    }
    puts("OK: debounce, hold, release, B1-B4, single LEDs and RGB");
}
