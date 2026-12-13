#pragma once

#include "driver/gpio.h"

typedef struct {
    gpio_num_t pin_servo;
} sg90_servo_t;

void sg90_init(sg90_servo_t *servo, gpio_num_t pin_servo);
void sg90_set_servo_angle(sg90_servo_t *servo, int angle);