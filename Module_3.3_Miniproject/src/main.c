#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/pulse_cnt.h"

#define ENCODER_GPIO_A 15
#define ENCODER_GPIO_B 16

pcnt_unit_handle_t pcnt_unit = NULL;
pcnt_channel_handle_t pcnt_channel_0 = NULL;
pcnt_channel_handle_t pcnt_channel_1 = NULL;

void setup_encoder_pcnt(void)
{
    pcnt_unit_config_t unit_config = {
        .high_limit = 10000,
        .low_limit = -10000,
        .flags.accum_count = true,       // звір з pulse_cnt.h своєї версії IDF — може бути .flags.accum_count
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &pcnt_unit));

    // Канал 0: A — edge (тригер лічби), B — level (визначає напрямок)
    pcnt_chan_config_t chan_config_0 = {
        .edge_gpio_num = ENCODER_GPIO_A,
        .level_gpio_num = ENCODER_GPIO_B,
    };
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_config_0, &pcnt_channel_0));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_channel_0,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(pcnt_channel_0,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    // Канал 1: B — edge, A — level (зворотні ролі — ловимо решту переходів)
    pcnt_chan_config_t chan_config_1 = {
        .edge_gpio_num = ENCODER_GPIO_B,
        .level_gpio_num = ENCODER_GPIO_A,
    };
    ESP_ERROR_CHECK(pcnt_new_channel(pcnt_unit, &chan_config_1, &pcnt_channel_1));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_channel_1,
        PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(pcnt_channel_1,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE));

    // Викликати ПІСЛЯ pcnt_new_channel (бо pcnt_new_channel скидає налаштування GPIO)
    gpio_set_pull_mode(ENCODER_GPIO_A, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(ENCODER_GPIO_B, GPIO_PULLUP_ONLY);

    // апаратний аналог RC-фільтра з Кроку 4
    pcnt_glitch_filter_config_t filter_config = { .max_glitch_ns = 1000 };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config));

    ESP_ERROR_CHECK(pcnt_unit_enable(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(pcnt_unit));
    ESP_LOGI("ENCODER", "PCNT X4 Quadrature Mode Initialized");
}

int last_detent = 0;

void app_main(void)
{
    setup_encoder_pcnt();

    while (1) {
        int count;
        // CPU лише ЗАПИТУЄ готове число
        ESP_ERROR_CHECK(pcnt_unit_get_count(pcnt_unit, &count));

        int current_detent = count / 4; // Відкидає проміжні значення (-7/4 = -1, -3/4 = 0 і т.д.)

        if (current_detent != last_detent) {
            ESP_LOGI("ENCODER", "Click: %d (raw: %d)", current_detent, count);
            last_detent = current_detent;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}