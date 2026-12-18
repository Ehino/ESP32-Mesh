#pragma once
#include "Color.h"
#include "esp_err.h"

namespace Phone {
esp_err_t configureAP();
esp_err_t start();
void update(Color color, unsigned count);
bool takeCommand(Color &color);
}
