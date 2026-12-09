#include "hal_stepper.h"

#include "esp_log.h"

static const char *TAG = "hal_stepper";

#include <stdbool.h>

#ifdef BAROMETER_COMMISSIONING
#include "hal_stepper_commissioning.h"
#endif
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STEPPER_AIN1 GPIO_NUM_25
#define STEPPER_AIN2 GPIO_NUM_26
#define STEPPER_BIN1 GPIO_NUM_27
#define STEPPER_BIN2 GPIO_NUM_14
#define STEPPER_STBY GPIO_NUM_32

#if configTICK_RATE_HZ != 1000
#error "Continuous motor motion requires a 1000 Hz FreeRTOS tick"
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

static esp_err_t set_coil(gpio_num_t in1, gpio_num_t in2, int8_t polarity)
{
    esp_err_t err = gpio_set_level(in1, polarity > 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set coil GPIO %d (err %d)", (int)in1, (int)err);
        return err;
    }

    err = gpio_set_level(in2, polarity < 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set coil GPIO %d (err %d)", (int)in2, (int)err);
    }
    return err;
}

esp_err_t hal_stepper_init(void)
{
    s_initialized = false;
    esp_err_t err = gpio_set_level(STEPPER_STBY, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set standby low (err %d)", (int)err);
        return err;
    }

    const gpio_config_t standby = {
        .pin_bit_mask = UINT64_C(1) << STEPPER_STBY,
        .mode = GPIO_MODE_OUTPUT,
    };
    err = gpio_config(&standby);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure standby GPIO (err %d)", (int)err);
        return err;
    }
    err = set_coil(STEPPER_AIN1, STEPPER_AIN2, 0);
    if (err != ESP_OK) {
        return err;
    }
    err = set_coil(STEPPER_BIN1, STEPPER_BIN2, 0);
    if (err != ESP_OK) {
        return err;
    }
    const gpio_config_t coils = {
        .pin_bit_mask = (UINT64_C(1) << STEPPER_AIN1) | (UINT64_C(1) << STEPPER_AIN2)
                      | (UINT64_C(1) << STEPPER_BIN1) | (UINT64_C(1) << STEPPER_BIN2),
        .mode = GPIO_MODE_OUTPUT,
    };
    err = gpio_config(&coils);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure coil GPIOs (err %d)", (int)err);
        return err;
    }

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

    const uint8_t next_phase =
        (uint8_t)((s_phase + (direction > 0 ? 1 : 5)) % 6);
    esp_err_t err = set_coil(STEPPER_AIN1, STEPPER_AIN2, s_phases[next_phase][0]);
    if (err != ESP_OK) {
        return err;
    }
    err = set_coil(STEPPER_BIN1, STEPPER_BIN2, s_phases[next_phase][1]);
    if (err != ESP_OK) {
        return err;
    }
    err = gpio_set_level(STEPPER_STBY, 1);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable motor driver (err %d)", (int)err);
        return err;
    }
    s_phase = next_phase;
    return ESP_OK;
}

esp_err_t hal_stepper_step(int8_t direction)
{
    bool can_move = s_initialized && (direction == 1 || direction == -1);
    esp_err_t err = advance_phase(direction);
    if (err != ESP_OK) {
        if (can_move) {
            esp_err_t sleep_err = hal_stepper_sleep();
            if (sleep_err != ESP_OK) {
                ESP_LOGE(TAG, "Standby failed after step (err %d)", (int)sleep_err);
            }
        }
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

static esp_err_t move_steps(int8_t direction, uint32_t steps, uint32_t *completed_steps,
                            esp_err_t (*check_abort)(void), bool release_on_success)
{
    if (completed_steps != NULL) {
        *completed_steps = 0U;
    }
    if ((direction != 1 && direction != -1) || steps == 0U || completed_steps == NULL) {
        ESP_LOGE(TAG, "Invalid bounded move");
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
                ESP_LOGW(TAG, "Move stopped at step %lu (err %d)",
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
        ++*completed_steps;
    }

    if (err != ESP_OK || release_on_success) {
        esp_err_t sleep_err = hal_stepper_sleep();
        if (sleep_err != ESP_OK) {
            ESP_LOGE(TAG, "Standby failed after move (err %d)", (int)sleep_err);
        }
        return err != ESP_OK ? err : sleep_err;
    }
    return ESP_OK;
}

esp_err_t hal_stepper_move(int8_t direction, uint32_t steps, uint32_t *completed_steps)
{
    return move_steps(direction, steps, completed_steps, NULL, false);
}

#ifdef BAROMETER_COMMISSIONING
esp_err_t hal_stepper_commissioning_move(int8_t direction, uint32_t steps,
                                       esp_err_t (*check_abort)(void))
{
    uint32_t completed_steps;
    return move_steps(direction, steps, &completed_steps, check_abort, true);
}
#endif

esp_err_t hal_stepper_sleep(void)
{
    if (!s_initialized) {
        ESP_LOGE(TAG, "Stepper not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = gpio_set_level(STEPPER_STBY, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set standby low (err %d)", (int)err);
    }

    esp_err_t coil_err = set_coil(STEPPER_AIN1, STEPPER_AIN2, 0);
    if (coil_err != ESP_OK && err == ESP_OK) {
        err = coil_err;
    }
    coil_err = set_coil(STEPPER_BIN1, STEPPER_BIN2, 0);
    if (coil_err != ESP_OK && err == ESP_OK) {
        err = coil_err;
    }
    return err;
}
