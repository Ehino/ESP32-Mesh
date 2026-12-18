#include "Hardware.h"
#include "Config.h"
#include "Clock.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

namespace Hardware {
namespace {
struct Button {
    bool raw;
    bool stable;
    uint32_t changedAt;
};
Button keys[4];
adc_oneshot_unit_handle_t adc;

uint16_t readAdc(adc_channel_t channel) {
    int value = 0;
    if (adc_oneshot_read(adc, channel, &value) != ESP_OK) return 0;
    return value;
}
const uint8_t leds[] = {Config::red, Config::green, Config::blue};
const uint8_t rgb[] = {Config::rgbRed, Config::rgbGreen, Config::rgbBlue};

bool down(unsigned i) {
    return gpio_get_level(static_cast<gpio_num_t>(Config::buttons[i])) == Config::pressedHigh;
}
}

void begin() {
    // gpio_config выбирает функцию GPIO в IO_MUX, в том числе для JTAG GPIO12–14.
    gpio_config_t pins{};
    pins.mode = GPIO_MODE_INPUT;
    for (auto pin : Config::buttons) pins.pin_bit_mask |= 1ULL << pin;
    ESP_ERROR_CHECK(gpio_config(&pins));  // GPIO34–39 без внутренних подтяжек
    pins.pin_bit_mask = 0;
    pins.mode = GPIO_MODE_OUTPUT;
    for (auto pin : leds) pins.pin_bit_mask |= 1ULL << pin;
    for (auto pin : rgb) pins.pin_bit_mask |= 1ULL << pin;
    ESP_ERROR_CHECK(gpio_config(&pins));
    setColor(Color::Off);

    for (unsigned i = 0; i < 4; ++i) {
        bool initial = down(i);
        keys[i] = {initial, initial, millis()};
    }
    static_assert(Config::light == 33 && Config::pot == 32, "Check ADC1 channel mapping");
    adc_oneshot_unit_init_cfg_t unit{};
    unit.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
    adc_oneshot_chan_cfg_t channel{};
    channel.bitwidth = ADC_BITWIDTH_12;
    channel.atten = ADC_ATTEN_DB_12;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, ADC_CHANNEL_4, &channel));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, ADC_CHANNEL_5, &channel));
}

uint8_t presses() {
    const uint32_t now = millis();
    uint8_t result = 0;
    for (unsigned i = 0; i < 4; ++i) {
        auto &key = keys[i];
        bool sample = down(i);
        if (sample != key.raw) {
            key.raw = sample;
            key.changedAt = now;
        }
        if (sample != key.stable && now - key.changedAt >= Config::debounceMs) {
            key.stable = sample;
            if (sample) result |= 1u << i;
        }
    }
    return result;
}

void setColor(Color color) {
    for (unsigned i = 0; i < 3; ++i) {
        const bool active = static_cast<unsigned>(color) == i + 1;
        gpio_set_level(static_cast<gpio_num_t>(leds[i]), active == Config::ledHigh);
        gpio_set_level(static_cast<gpio_num_t>(rgb[i]), active == Config::rgbHigh);
    }
}

uint16_t readLight() {
    return readAdc(ADC_CHANNEL_5);
}
uint16_t readPot() {
    return readAdc(ADC_CHANNEL_4);
}
}
