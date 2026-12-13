#pragma once

#include <stdint.h>

typedef struct {
    uint8_t pin_clk;
    uint8_t pin_dt;
} hw040_encoder_t;

void hw040_init(hw040_encoder_t *encoder, uint8_t pin_clk, uint8_t pin_dt);
void hw040_setup_encoder_pcnt(hw040_encoder_t *encoder);
int hw040_get_encoder_count(hw040_encoder_t *encoder);