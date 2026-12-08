#include "hal_stepper.h"

#include "esp_log.h"

static const char *TAG = "hal_stepper";

#ifdef BAROMETER_COMMISSIONING

#include <stdbool.h>

#include "hal_stepper_commissioning.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STEPPER_AIN1 GPIO_NUM_25
#define STEPPER_AIN2 GPIO_NUM_26
#define STEPPER_BIN1 GPIO_NUM_27
#define STEPPER_BIN2 GPIO_NUM_14
#define STEPPER_STBY GPIO_NUM_32

#if configTICK_RATE_HZ != 1000
#error "Continuous commissioning motion requires a 1000 Hz FreeRTOS tick"
#endif

#define STEPPER_START_DELAY_MS 19U
#define STEPPER_CRUISE_DELAY_MS 3U
#define STEPPER_ACCELERATION_STEPS 16U
#define STEPPER_DECELERATION_STEPS 64U

/* X27 series datasheet, figure 8: coil 1 and coil 2, respectively. */
static const int8_t s_phases[6][2] = {
    {1, 1}, {1, 0}, {0, -1}, {-1, -1}, {-1, 0}, {0, 1},
};
static uint8_t s_phase;
static bool s_initialized;

static void set_coil(gpio_num_t in1, gpio_num_t in2, int8_t polarity)
{
    ESP_ERROR_CHECK(gpio_set_level(in1, polarity > 0));
    ESP_ERROR_CHECK(gpio_set_level(in2, polarity < 0));
}

esp_err_t hal_stepper_init(void)
{
    ESP_ERROR_CHECK(gpio_set_level(STEPPER_STBY, 0));
    const gpio_config_t standby = {
        .pin_bit_mask = UINT64_C(1) << STEPPER_STBY,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&standby));

    set_coil(STEPPER_AIN1, STEPPER_AIN2, 0);
    set_coil(STEPPER_BIN1, STEPPER_BIN2, 0);
    const gpio_config_t coils = {
        .pin_bit_mask = (UINT64_C(1) << STEPPER_AIN1) | (UINT64_C(1) << STEPPER_AIN2)
                      | (UINT64_C(1) << STEPPER_BIN1) | (UINT64_C(1) << STEPPER_BIN2),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&coils));

    s_phase = 0;
    s_initialized = true;
    return ESP_OK;
}

static esp_err_t advance_phase(int8_t direction)
{
    if (direction != 1 && direction != -1) {
        ESP_LOGE(TAG, "Invalid direction: %d", (int)direction);
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_initialized) {
        ESP_LOGE(TAG, "Stepper not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    s_phase = (uint8_t)((s_phase + (direction > 0 ? 1 : 5)) % 6);
    set_coil(STEPPER_AIN1, STEPPER_AIN2, s_phases[s_phase][0]);
    set_coil(STEPPER_BIN1, STEPPER_BIN2, s_phases[s_phase][1]);
    ESP_ERROR_CHECK(gpio_set_level(STEPPER_STBY, 1));
    return ESP_OK;
}

esp_err_t hal_stepper_step(int8_t direction)
{
    esp_err_t err = advance_phase(direction);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(STEPPER_START_DELAY_MS) + 1);
    return hal_stepper_sleep();
}

static uint32_t ramp_delay_ms(uint32_t progress, uint32_t ramp_steps)
{
    if (progress > ramp_steps) {
        progress = ramp_steps;
    }
    return STEPPER_START_DELAY_MS
           - (STEPPER_START_DELAY_MS - STEPPER_CRUISE_DELAY_MS) * progress / ramp_steps;
}

esp_err_t hal_stepper_commissioning_move(int8_t direction, uint32_t steps,
                                       esp_err_t (*check_abort)(void))
{
    if ((direction != 1 && direction != -1) || steps == 0U) {
        ESP_LOGE(TAG, "Invalid commissioning move");
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_initialized) {
        ESP_LOGE(TAG, "Stepper not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = ESP_OK;
    for (uint32_t step = 0U; step < steps; ++step) {
        if (check_abort != NULL) {
            err = check_abort();
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Commissioning move stopped at step %lu (err %d)",
                         (unsigned long)step, (int)err);
                break;
            }
        }
        err = advance_phase(direction);
        if (err != ESP_OK) {
            break;
        }
        uint32_t delay_ms = ramp_delay_ms(step, STEPPER_ACCELERATION_STEPS);
        uint32_t braking_ms = ramp_delay_ms(steps - 1U - step, STEPPER_DECELERATION_STEPS);
        if (braking_ms > delay_ms) {
            delay_ms = braking_ms;
        }
        /* One tick of margin avoids a shorter hold at a tick boundary. */
        vTaskDelay(pdMS_TO_TICKS(delay_ms) + 1);
    }

    esp_err_t sleep_err = hal_stepper_sleep();
    if (sleep_err != ESP_OK) {
        ESP_LOGE(TAG, "Standby failed after commissioning move (err %d)", (int)sleep_err);
    }
    return err != ESP_OK ? err : sleep_err;
}

esp_err_t hal_stepper_sleep(void)
{
    if (!s_initialized) {
        ESP_LOGE(TAG, "Stepper not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    ESP_ERROR_CHECK(gpio_set_level(STEPPER_STBY, 0));
    set_coil(STEPPER_AIN1, STEPPER_AIN2, 0);
    set_coil(STEPPER_BIN1, STEPPER_BIN2, 0);
    return ESP_OK;
}

#else

esp_err_t hal_stepper_init(void)
{
    ESP_LOGE(TAG, "Stepper driver not commissioned; motor control unavailable");
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t hal_stepper_step(int8_t direction)
{
    if (direction != 1 && direction != -1) {
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_ERR_INVALID_STATE;
}

esp_err_t hal_stepper_sleep(void)
{
    return ESP_ERR_INVALID_STATE;
}

#endif
