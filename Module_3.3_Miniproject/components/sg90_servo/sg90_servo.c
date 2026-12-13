#include "sg90_servo.h"
#include <stdint.h>
#include "driver/ledc.h"
#include "esp_err.h"

#define SERVO_SPEED_MODE LEDC_LOW_SPEED_MODE
#define SERVO_CHANNEL LEDC_CHANNEL_0
#define SERVO_TIMER LEDC_TIMER_0
#define SERVO_RESOLUTION LEDC_TIMER_13_BIT

#define SERVO_FREQ_HZ 50
#define SERVO_PERIOD_US 20000U
#define SERVO_MIN_US 500U
#define SERVO_MAX_US 2500U
#define SERVO_DUTY_STEPS (1U << 13)

void sg90_init(sg90_servo_t *servo, gpio_num_t pin_servo) {

    servo->pin_servo = pin_servo;

    ledc_timer_config_t timer_config = {0};
    timer_config.speed_mode = SERVO_SPEED_MODE;
    timer_config.duty_resolution = SERVO_RESOLUTION;
    timer_config.timer_num = SERVO_TIMER;
    timer_config.freq_hz = SERVO_FREQ_HZ;
    timer_config.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer_config));

    ledc_channel_config_t channel_config = {0};
    channel_config.gpio_num = servo->pin_servo;
    channel_config.speed_mode = SERVO_SPEED_MODE;
    channel_config.channel = SERVO_CHANNEL;
    channel_config.intr_type = LEDC_INTR_DISABLE;
    channel_config.timer_sel = SERVO_TIMER;
    channel_config.duty = 0;
    channel_config.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&channel_config));
}

void sg90_set_servo_angle(sg90_servo_t *servo, int angle)
{
    if (angle < 0) {
        angle = 0;
    } else if (angle > 180) {
        angle = 180;
    }

    const uint32_t pulse_us = SERVO_MIN_US 
        + ((uint32_t)angle * (SERVO_MAX_US - SERVO_MIN_US)) / 180U;
    const uint32_t duty = (uint32_t)(((uint64_t)pulse_us * SERVO_DUTY_STEPS) / SERVO_PERIOD_US);

    ESP_ERROR_CHECK(ledc_set_duty(SERVO_SPEED_MODE, SERVO_CHANNEL, duty));
    ESP_ERROR_CHECK(ledc_update_duty(SERVO_SPEED_MODE, SERVO_CHANNEL));
}