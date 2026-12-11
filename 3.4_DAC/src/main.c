//PMW_MELODY: Програвання мелодії через PWM (LEDC) на ESP32-S3
#include <stdint.h>
#include <math.h>
#include "driver/gptimer.h"
#include "driver/ledc.h"
#include "hal/ledc_ll.h"
#include "soc/ledc_struct.h"
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "LEDC_MELODY";

// ---------- Конфігурація ----------
#define NUM_SAMPLES         112
#define SAMPLE_RATE_HZ      100000      // 100 кГц (10 мкс на переривання)
#define PWM_GPIO_NUM        4           // Перевірте: GPIO5 (або змініть на 4, якщо дріт на GPIO4)
#define PWM_CARRIER_HZ      312500      // Максимальна несуча для 8 біт (80 МГц / 256)

#define LEDC_MODE           LEDC_LOW_SPEED_MODE
#define LEDC_TIMER          LEDC_TIMER_0
#define LEDC_CHANNEL        LEDC_CHANNEL_0
#define LEDC_DUTY_RES       LEDC_TIMER_8_BIT

// ---------- Кнопки ----------
#define BUTTON0_PIN GPIO_NUM_0
#define BUTTON1_PIN GPIO_NUM_5
#define BUTTON2_PIN GPIO_NUM_6

// ---------- Фазовий акумулятор (fixed-point Q16) ----------
#define PHASE_FRAC_BITS     16
#define PHASE_ONE_SAMPLE    (1u << PHASE_FRAC_BITS)

// ---------- Ноти ----------
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523

// ---------- Глобальні змінні ----------
static uint8_t sine_table[NUM_SAMPLES];
static gptimer_handle_t gptimer = NULL;

static volatile uint32_t phase_acc  = 0;
static volatile uint32_t phase_step = 0;

// Initialize Button (Input with Pull-up)
static void gpio_init(void)
{
    gpio_config_t btn_conf0 = {.pin_bit_mask = (1ULL << BUTTON0_PIN),
                              .mode = GPIO_MODE_INPUT,
                              .pull_up_en = GPIO_PULLUP_ENABLE,
                              .pull_down_en = GPIO_PULLDOWN_DISABLE,
                              .intr_type = GPIO_INTR_DISABLE};
    ESP_ERROR_CHECK(gpio_config(&btn_conf0));

    gpio_config_t btn_conf1 = {.pin_bit_mask = (1ULL << BUTTON1_PIN),
                              .mode = GPIO_MODE_INPUT,
                              .pull_up_en = GPIO_PULLUP_ENABLE,
                              .pull_down_en = GPIO_PULLDOWN_DISABLE,
                              .intr_type = GPIO_INTR_DISABLE};
    ESP_ERROR_CHECK(gpio_config(&btn_conf1));

    gpio_config_t btn_conf2 = {.pin_bit_mask = (1ULL << BUTTON2_PIN),
                              .mode = GPIO_MODE_INPUT,
                              .pull_up_en = GPIO_PULLUP_ENABLE,
                              .pull_down_en = GPIO_PULLDOWN_DISABLE,
                              .intr_type = GPIO_INTR_DISABLE};
    ESP_ERROR_CHECK(gpio_config(&btn_conf2));
}

// ---------- ISR: прямий запис у регістри LEDC без м’ютексів ----------
static bool IRAM_ATTR on_timer_alarm(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *ctx)
{
    uint32_t step = phase_step;
    uint32_t duty = 0;

    if (step != 0) {
        uint32_t idx = (phase_acc >> PHASE_FRAC_BITS) % NUM_SAMPLES;
        duty = sine_table[idx];
        phase_acc += step;
    } else {
        phase_acc = 0;
    }

    ledc_ll_set_duty_int_part(&LEDC, LEDC_MODE, LEDC_CHANNEL, duty);
    ledc_ll_set_duty_start(&LEDC, LEDC_MODE, LEDC_CHANNEL);
    ledc_ll_ls_channel_update(&LEDC, LEDC_MODE, LEDC_CHANNEL);

    return false;
}

// ---------- Побудова таблиці синуса ----------
static void build_sine_table(void)
{
    for (int i = 0; i < NUM_SAMPLES; i++) {
        sine_table[i] = (uint8_t)(128 + 127 * sinf(2.0f * (float)M_PI * i / NUM_SAMPLES));
    }
    ESP_LOGI(TAG, "Sine table built (%d samples)", NUM_SAMPLES);
}

// ---------- Ініціалізація LEDC (PWM) ----------
static void init_ledc(void)
{
    ledc_timer_config_t timer_cfg = {
        .speed_mode      = LEDC_MODE,
        .duty_resolution = LEDC_DUTY_RES,
        .timer_num       = LEDC_TIMER,
        .freq_hz         = PWM_CARRIER_HZ,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_cfg));

    ledc_channel_config_t channel_cfg = {
        .gpio_num   = PWM_GPIO_NUM,
        .speed_mode = LEDC_MODE,
        .channel    = LEDC_CHANNEL,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = LEDC_TIMER,
        .duty       = 0,
        .hpoint     = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel_cfg));
    ESP_LOGI(TAG, "LEDC initialized on GPIO%d, carrier=%d Hz", PWM_GPIO_NUM, PWM_CARRIER_HZ);
}

// ---------- Ініціалізація gptimer ----------
static void init_gptimer(void)
{
    gptimer_config_t timer_cfg = {
        .clk_src       = GPTIMER_CLK_SRC_DEFAULT,
        .direction     = GPTIMER_COUNT_UP,
        .resolution_hz = 1000000,
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&timer_cfg, &gptimer));

    gptimer_event_callbacks_t cbs = { .on_alarm = on_timer_alarm };
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(gptimer, &cbs, NULL));
    ESP_ERROR_CHECK(gptimer_enable(gptimer));

    gptimer_alarm_config_t alarm_cfg = {
        .alarm_count = 10,
        .reload_count = 0,
        .flags.auto_reload_on_alarm = true,
    };
    ESP_ERROR_CHECK(gptimer_set_alarm_action(gptimer, &alarm_cfg));
    ESP_ERROR_CHECK(gptimer_start(gptimer));
    ESP_LOGI(TAG, "gptimer started, ISR rate=%d Hz", SAMPLE_RATE_HZ);
}

static void handleNote(
    uint16_t note,
    gpio_num_t button_pin,
    int button_state,
    int *button_last_state)
{
    if (button_state == *button_last_state) {
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(50)); // Simple debounce

    int stable_state = gpio_get_level(button_pin);
    if (stable_state != button_state) {
        return; // Стан змінився під час затримки — імовірне брязкання
    }

    if (stable_state == 0) {
        phase_acc = 0;
        phase_step = (uint32_t)(
            ((float)note * NUM_SAMPLES / SAMPLE_RATE_HZ) * PHASE_ONE_SAMPLE
        );
        ESP_LOGI(TAG, "Button pressed. Playing note %d Hz", note);
    } else {
        phase_step = 0;
        ESP_LOGI(TAG, "Button released. Stopping note %d Hz", note);
    }

    *button_last_state = stable_state;
}

// ---------- app_main ----------
void app_main(void)
{
    gpio_init();
    build_sine_table();
    init_ledc();
    init_gptimer();
    
    // 1 = unpressed (due to internal pull-up)
    int button0_last_state = 1;
    int button1_last_state = 1;
    int button2_last_state = 1;

    while (1) {

        int button0_state = gpio_get_level(BUTTON0_PIN);
        int button1_state = gpio_get_level(BUTTON1_PIN);
        int button2_state = gpio_get_level(BUTTON2_PIN);

        handleNote(NOTE_E4, BUTTON0_PIN, button0_state, &button0_last_state);
        handleNote(NOTE_C4, BUTTON1_PIN, button1_state, &button1_last_state);
        handleNote(NOTE_D4, BUTTON2_PIN, button2_state, &button2_last_state);

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}