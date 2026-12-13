#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "hw040_encoder.h"
#include "sg90_servo.h"

#define ENCODER_GPIO_A 15
#define ENCODER_GPIO_B 16
#define SERVO_GPIO GPIO_NUM_18

hw040_encoder_t encoder;
sg90_servo_t servo;
void app_main(void)
{
    hw040_init(&encoder, ENCODER_GPIO_A, ENCODER_GPIO_B);
    hw040_setup_encoder_pcnt(&encoder);

    sg90_init(&servo, SERVO_GPIO);
    sg90_set_servo_angle(&servo, 0);

    while (1) {
        
        int count = hw040_get_encoder_count(&encoder);
        
        sg90_set_servo_angle(&servo, count);

        ESP_LOGI("ENCODER", "Detect: %d, Angle: %d", count, count);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}