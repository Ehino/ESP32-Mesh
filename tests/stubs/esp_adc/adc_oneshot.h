#pragma once
extern int levels[40];
using adc_oneshot_unit_handle_t = int;
using adc_channel_t = int;
constexpr int ADC_UNIT_1 = 0, ADC_CHANNEL_4 = 4, ADC_CHANNEL_5 = 5;
constexpr int ADC_BITWIDTH_12 = 12, ADC_ATTEN_DB_12 = 12;
struct adc_oneshot_unit_init_cfg_t { int unit_id; };
struct adc_oneshot_chan_cfg_t { int atten, bitwidth; };
inline int adc_oneshot_new_unit(const adc_oneshot_unit_init_cfg_t *, int *unit) {
    *unit = ADC_UNIT_1;
    return 0;
}
inline int adc_oneshot_config_channel(int, int, const adc_oneshot_chan_cfg_t *) { return 0; }
inline int adc_oneshot_read(int, int channel, int *value) {
    *value = levels[channel == ADC_CHANNEL_4 ? 32 : 33];
    return 0;
}
