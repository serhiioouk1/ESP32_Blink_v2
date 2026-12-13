#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "hw040_encoder.h"

#define ENCODER_GPIO_A 15
#define ENCODER_GPIO_B 16

hw040_encoder_t encoder;
void app_main(void)
{
    init(&encoder, ENCODER_GPIO_A, ENCODER_GPIO_B);
    setup_encoder_pcnt(&encoder);

    while (1) {
        
        int count = get_encoder_count(&encoder);
        
        ESP_LOGI("ENCODER", "Detect: %d", count);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}