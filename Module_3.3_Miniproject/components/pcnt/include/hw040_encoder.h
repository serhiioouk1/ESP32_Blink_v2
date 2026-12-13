#pragma once

#include <stdint.h>

// 1. Структура (заміна полів класу)
typedef struct {
    uint8_t pin_clk;
    uint8_t pin_dt;
} hw040_encoder_t;

void init(hw040_encoder_t *encoder, uint8_t pin_clk, uint8_t pin_dt);
void setup_encoder_pcnt(hw040_encoder_t *encoder);
int get_encoder_count(hw040_encoder_t *encoder);