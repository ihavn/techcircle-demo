#include "hal_stepper.h"

#include "esp_log.h"

/*
 * Safe placeholder implementation.
 *
 * Motor commissioning is pending: the motor variant, coil wiring, step
 * sequence, direction, timing, and travel are not validated (project
 * specification, section 5.3). Per the specification, the motor must not
 * be energized before validation, so this implementation touches no GPIO
 * and reports that the driver is unavailable. The application treats the
 * resulting homing failure as "position unknown" and inhibits movement.
 *
 * Replace this file with the real TB6612FNG driver during controlled
 * commissioning (implementation plan, stage 6).
 */

static const char *TAG = "hal_stepper";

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
