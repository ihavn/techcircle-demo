#include "hal_stepper.h"

#include "esp_log.h"

static const char *TAG = "hal_stepper";

#ifdef BAROMETER_COMMISSIONING

#include <stdbool.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define STEPPER_AIN1 GPIO_NUM_25
#define STEPPER_AIN2 GPIO_NUM_26
#define STEPPER_BIN1 GPIO_NUM_27
#define STEPPER_BIN2 GPIO_NUM_14
#define STEPPER_STBY GPIO_NUM_32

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

esp_err_t hal_stepper_step(int8_t direction)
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
    vTaskDelay(pdMS_TO_TICKS(100) + 1);
    return hal_stepper_sleep();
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
