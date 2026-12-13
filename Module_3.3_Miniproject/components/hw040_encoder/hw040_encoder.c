#include "hw040_encoder.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"

static int last_detent = 0;
static pcnt_unit_handle_t pcnt_unit = NULL;

void hw040_init(hw040_encoder_t *encoder, uint8_t pin_clk, uint8_t pin_dt){
    encoder->pin_clk = pin_clk;
    encoder->pin_dt = pin_dt;
}

void hw040_setup_encoder_pcnt(hw040_encoder_t *encoder) {
    
    pcnt_channel_handle_t pcnt_channel_0 = NULL;
    pcnt_channel_handle_t pcnt_channel_1 = NULL;

    pcnt_unit_config_t unit_config = {
        .high_limit = 10000,
        .low_limit = -10000,
        .flags.accum_count = true,       // звір з pulse_cnt.h своєї версії IDF — може бути .flags.accum_count
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &pcnt_unit));

    // Канал 0: A — edge (тригер лічби), B — level (визначає напрямок)
    pcnt_chan_config_t chan_config_0 = {
        .edge_gpio_num =  encoder->pin_clk,
        .level_gpio_num = encoder->pin_dt,
    };
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_config_0, &pcnt_channel_0));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_channel_0,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(pcnt_channel_0,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    // Канал 1: B — edge, A — level (зворотні ролі — ловимо решту переходів)
    pcnt_chan_config_t chan_config_1 = {
        .edge_gpio_num = encoder->pin_dt,
        .level_gpio_num = encoder->pin_clk,
    };
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_config_1, &pcnt_channel_1));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_channel_1,
        PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(pcnt_channel_1,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    // Викликати ПІСЛЯ pcnt_new_channel (бо pcnt_new_channel скидає налаштування GPIO)
    gpio_set_pull_mode(encoder->pin_clk, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(encoder->pin_dt, GPIO_PULLUP_ONLY);

    // апаратний аналог RC-фільтра з Кроку 4
    pcnt_glitch_filter_config_t filter_config = { .max_glitch_ns = 1000 };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config));

    ESP_ERROR_CHECK(pcnt_unit_enable(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(pcnt_unit));
}


int hw040_get_encoder_count(hw040_encoder_t *encoder) {
    int count;
    
    // CPU лише ЗАПИТУЄ готове число
    ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit, &count));

    /*int current_detent = count / 4; // Відкидає проміжні значення (-7/4 = -1, -3/4 = 0 і т.д.)

    if (current_detent != last_detent) {
        
        last_detent = current_detent;
    }*/

    return count;
}