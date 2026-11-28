#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MOTOR_PWM";

#define MOTOR_PIN         5
#define POT_CHANNEL       ADC_CHANNEL_0     // GPIO1 на ESP32-S3
#define MOTOR_LEDC_CH     LEDC_CHANNEL_1
#define MOTOR_LEDC_TIMER  LEDC_TIMER_1
#define MOTOR_FREQ_HZ     20000             // 20 кГц — вище чутного діапазону, мотор не «пищить»
#define MOTOR_RES         LEDC_TIMER_10_BIT

#define LED2_PIN      4
#define LEDC_CHANNEL LEDC_CHANNEL_3

// map(): переносимо x з діапазону [in_min..in_max] у [out_min..out_max]
long map_range(long x, long in_min, long in_max, long out_min, long out_max)
{
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void app_main(void)
{
    // --- Ініціалізація LEDC для керування мотором ---
    ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = MOTOR_RES,
        .timer_num = MOTOR_LEDC_TIMER,
        .freq_hz = MOTOR_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer_cfg);

    // --- Канал для керування мотором ---
    ledc_channel_config_t channel_cfg = {
        .gpio_num = MOTOR_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = MOTOR_LEDC_CH,
        .timer_sel = MOTOR_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_channel_config(&channel_cfg);

    // --- Додатковий канал для LED на платі ---
    ledc_channel_config_t channel2_cfg = {
        .gpio_num = LED2_PIN, 
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL, 
        .timer_sel = MOTOR_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_channel_config(&channel2_cfg);

    // --- Ініціалізація ADC1 (oneshot) для потенціометра ---
    adc_oneshot_unit_handle_t adc1_handle = NULL;
    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &adc1_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,   // 12 біт (0..4095) на ESP32-S3
        .atten = ADC_ATTEN_DB_12,           // повний діапазон ~0..3.3 В (у ESP-IDF v5.x заміна DB_11)
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, POT_CHANNEL, &chan_cfg));

    while (1) {
        int pot_raw = 0;
        ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, POT_CHANNEL, &pot_raw)); // 0..4095
        int duty = (int)map_range(pot_raw, 0, 4095, 0, 1023);                   // масштабуємо під 10-бітний duty

        ledc_set_duty(LEDC_LOW_SPEED_MODE, MOTOR_LEDC_CH, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, MOTOR_LEDC_CH);

        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL); // БЕЗ цього виклику зміна НЕ застосується!

        ESP_LOGI(TAG, "pot=%4d -> speed=%3d%% (duty=%4d)", pot_raw, (duty * 100) / 1023, duty);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}