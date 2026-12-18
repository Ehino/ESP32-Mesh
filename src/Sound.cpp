#include "Sound.h"
#include "Config.h"
#include "Volume.h"
#include "Clock.h"
#include "Hardware.h"
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "driver/ledc.h"
#include <cstdio>
#include <cstring>
#include <soc/ledc_struct.h>

namespace Sound {
namespace {
extern const uint8_t da[] asm("_binary_da_pcm_start");
extern const uint8_t daEnd[] asm("_binary_da_pcm_end");
extern const uint8_t doubleU[] asm("_binary_doubleu_pcm_start");
extern const uint8_t doubleUEnd[] asm("_binary_doubleu_pcm_end");

gptimer_handle_t timer = nullptr;
uint8_t buffer[16000];  // ISR читает только оперативную память
volatile size_t position = 0;
volatile size_t length = 0;
bool running = false;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

volatile uint32_t level = 0;  // 0..256, общее значение для loop и таймера этой платы

void readKnob() {
    static uint32_t lastRead = 0;
    static int filtered = -1;
    const uint32_t now = millis();
    if (filtered >= 0 && now - lastRead < 20) return;
    lastRead = now;
    const int raw = Hardware::readPot();
    filtered = filtered < 0 ? raw : (3 * filtered + raw + 2) / 4;
    const uint32_t next = Volume::gain(filtered);
    portENTER_CRITICAL(&lock);
    level = next;
    portEXIT_CRITICAL(&lock);
}

bool IRAM_ATTR tick(gptimer_handle_t, const gptimer_alarm_event_data_t *, void *) {
    portENTER_CRITICAL_ISR(&lock);
    // Старшие биты задают скважность, младшие четыре — дробная часть.
    auto &pwm = LEDC.channel_group[0].channel[0];
    const size_t current = position;
    pwm.duty.val = current < length ? Volume::scale(buffer[current], level) << 4 : 0;
    if (current < length) position = current + 1;
    pwm.conf1.duty_start = 1;
    portEXIT_CRITICAL_ISR(&lock);
    return false;
}
}

void begin() {
    if (!Config::soundEnabled) return;
    readKnob();
    ledc_timer_config_t pwm{};
    pwm.speed_mode = LEDC_HIGH_SPEED_MODE;
    pwm.duty_resolution = LEDC_TIMER_8_BIT;
    pwm.timer_num = LEDC_TIMER_0;
    pwm.freq_hz = 40000;
    pwm.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&pwm));

    ledc_channel_config_t channel{};
    channel.gpio_num = Config::buzzer;
    channel.speed_mode = LEDC_HIGH_SPEED_MODE;
    channel.channel = LEDC_CHANNEL_0;
    channel.timer_sel = LEDC_TIMER_0;
    ESP_ERROR_CHECK(ledc_channel_config(&channel));

    gptimer_config_t config{};
    config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
    config.direction = GPTIMER_COUNT_UP;
    config.resolution_hz = 2000000;
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));
    gptimer_event_callbacks_t callbacks{};
    callbacks.on_alarm = tick;
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, nullptr));
    gptimer_alarm_config_t alarm{};
    alarm.alarm_count = 125;
    alarm.flags.auto_reload_on_alarm = true;
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &alarm));
    ESP_ERROR_CHECK(gptimer_enable(timer));
}

void play(Clip clip) {
    if (!timer) return;
    if (!level) {
        puts("[AUDIO] muted");
        return;
    }
    const bool off = clip == Clip::Da;
    const uint8_t *data = off ? da : doubleU;
    const size_t size = (off ? daEnd : doubleUEnd) - data;
    if (!size || size > sizeof(buffer)) return;

    // Новое событие прерывает предыдущее. Время воспроизведения не блокирует Mesh.
    if (running) ESP_ERROR_CHECK(gptimer_stop(timer));
    portENTER_CRITICAL(&lock);
    length = 0;
    portEXIT_CRITICAL(&lock);
    memcpy(buffer, data, size);
    portENTER_CRITICAL(&lock);
    position = 0;
    length = size;
    portEXIT_CRITICAL(&lock);
    ESP_ERROR_CHECK(gptimer_set_raw_count(timer, 0));
    ESP_ERROR_CHECK(gptimer_start(timer));
    running = true;
    printf("[AUDIO] %s %u ms\n", off ? "da" : "double-u", unsigned(size / 16));
}

unsigned volumePercent() {
    const unsigned percent = (level * 100u + 128u) / 256u;
    return level && !percent ? 1 : percent;
}

void update() {
    if (timer) readKnob();
    if (running && position >= length) {
        ESP_ERROR_CHECK(gptimer_stop(timer));
        ESP_ERROR_CHECK(ledc_set_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0, 0));
        ESP_ERROR_CHECK(ledc_update_duty(LEDC_HIGH_SPEED_MODE, LEDC_CHANNEL_0));
        running = false;
        puts("[AUDIO] done");
    }
}
}
