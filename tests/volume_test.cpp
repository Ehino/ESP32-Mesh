#include "Volume.h"
#include <cassert>
#include <cstdio>

int main() {
    assert(Volume::gain(100) == 0);
    assert(Volume::gain(2050) == 128);
    assert(Volume::gain(4000) == 256);
    for (unsigned raw = 1; raw <= 4095; ++raw)
        assert(Volume::gain(raw) >= Volume::gain(raw - 1));
    for (unsigned sample = 0; sample < 256; ++sample) {
        assert(Volume::scale(sample, 0) == 0);
        assert(Volume::scale(sample, 128) == (sample + 1) / 2);
        assert(Volume::scale(sample, 256) == sample);
    }
    puts("OK: volume limits, monotonicity and PCM scaling");
}
