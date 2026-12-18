#include "Sound.h"
#include "Hardware.h"
#include "MeshNetwork.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>

extern "C" void app_main() {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 256, 0, 0, nullptr, 0));
    Hardware::begin();
    Sound::begin();
    MeshNetwork::begin();

    while (true) {
        MeshNetwork::update();
        Sound::update();
        const uint8_t events = Hardware::presses();
        if (events) {
            const Color color = buttonColor(events);
            printf("[BUTTON] mask=%u %s\n", events, colorName(color));
            MeshNetwork::command(color);
        }
        // Цифры 1..4 в мониторе вызывают те же команды, что и кнопки.
        uint8_t key;
        if (uart_read_bytes(UART_NUM_0, &key, 1, 0) == 1 && key >= '1' && key <= '4')
            MeshNetwork::command(buttonColor(1u << (key - '1')));
        vTaskDelay(1);
    }
}
