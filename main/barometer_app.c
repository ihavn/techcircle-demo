#include "barometer_app.h"

#include "esp_log.h"

#include "barometer_scaling.h"
#include "hal_bme680.h"
#include "hal_stepper.h"

#define BAROMETER_APP_HOMING_STEPS     1050U
#define BAROMETER_APP_BACKOFF_STEPS    15U
#define BAROMETER_APP_HOMING_DIRECTION ((int8_t)-1)

/* Minimum difference, in steps, before the needle is moved (FR-04). */
#define BAROMETER_APP_DEADBAND_STEPS   2

static const char *TAG = "barometer_app";

static int32_t s_current_step;
static bool s_position_known;

void barometer_app_reset(void)
{
    s_current_step = 0;
    s_position_known = false;
}

bool barometer_app_position_known(void)
{
    return s_position_known;
}

int32_t barometer_app_current_step(void)
{
    return s_current_step;
}

esp_err_t barometer_app_home(void)
{
    s_position_known = false;

    uint32_t completed_steps = 0U;
    esp_err_t err = hal_stepper_move(BAROMETER_APP_HOMING_DIRECTION,
                                     BAROMETER_APP_HOMING_STEPS, &completed_steps);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Homing sweep failed after %lu steps (err %d); position unknown",
                 (unsigned long)completed_steps, (int)err);
        return err;
    }

    err = hal_stepper_move(1, BAROMETER_APP_BACKOFF_STEPS, &completed_steps);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Homing back-off failed after %lu steps (err %d); position unknown",
                 (unsigned long)completed_steps, (int)err);
        return err;
    }

    s_current_step = 0;
    s_position_known = true;
    ESP_LOGI(TAG, "Homing complete; zero set after clockwise back-off (step 0)");

    return ESP_OK;
}

esp_err_t barometer_app_process_sample(void)
{
    float pressure_hpa = 0.0f;

    esp_err_t err = hal_bme680_read_pressure(&pressure_hpa);
    if (err != ESP_OK) {
        /* ER-01: keep the current position; do not command the motor. */
        ESP_LOGW(TAG, "Pressure read failed (err %d); sample skipped", (int)err);
        return err;
    }

    int32_t target_step = 0;
    if (barometer_pressure_to_step(pressure_hpa, &target_step) != BAROMETER_SCALING_OK) {
        /* ER-03: reject non-finite readings without computing a position. */
        ESP_LOGW(TAG, "Invalid pressure reading rejected");
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_position_known) {
        ESP_LOGW(TAG, "Pressure %.1f hPa; needle position unknown, movement inhibited until homing succeeds",
                 (double)pressure_hpa);
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Pressure %.1f hPa (target step %ld, current %ld)", (double)pressure_hpa,
             (long)target_step, (long)s_current_step);

    int32_t delta = target_step - s_current_step;
    if (delta > -BAROMETER_APP_DEADBAND_STEPS && delta < BAROMETER_APP_DEADBAND_STEPS) {
        /* FR-04: within the deadband; the motor stays in standby. */
        return ESP_OK;
    }

    const int8_t direction = (delta > 0) ? (int8_t)1 : (int8_t)-1;
    uint32_t steps = (uint32_t)((delta > 0) ? delta : -delta);
    uint32_t completed_steps = 0U;
    err = hal_stepper_move(direction, steps, &completed_steps);
    s_current_step += direction * (int32_t)completed_steps;
    if (err != ESP_OK) {
        if (completed_steps < steps) {
            ESP_LOGE(TAG, "Motor step failed (err %d); position unknown until re-homed",
                     (int)err);
            s_position_known = false;
        } else {
            ESP_LOGE(TAG, "Motor standby failed (err %d); motor may still be energized",
                     (int)err);
        }
    }

    return err;
}
