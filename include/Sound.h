#pragma once

namespace Sound {
enum class Clip { DoubleU, Da };
void begin();
void play(Clip clip);
void update();
unsigned volumePercent();
}
