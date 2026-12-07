#include "barometer_app.h"

#include "esp_log.h"

#include "barometer_scaling.h"
#include "hal_bme680.h"
#include "hal_stepper.h"

/*
 * Proposed homing parameters (FR-01). NOT approved for hardware use until
 * validated against the actual motor, wiring, and dial mechanics. Host tests
 * exercise the logic with fakes only.
 */
#define BAROMETER_APP_HOMING_STEPS     650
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

/* Puts the driver in standby; a failure means the motor cannot be assumed
 * de-energized (FR-05). */
static esp_err_t barometer_app_sleep_motor(void)
{
    esp_err_t err = hal_stepper_sleep();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Motor standby failed (err %d); motor may still be energized", (int)err);
    }

    return err;
}

esp_err_t barometer_app_home(void)
{
    s_position_known = false;

    for (int32_t i = 0; i < BAROMETER_APP_HOMING_STEPS; ++i) {
        esp_err_t err = hal_stepper_step(BAROMETER_APP_HOMING_DIRECTION);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Homing failed at step %ld (err %d); position unknown", (long)i,
                     (int)err);
            (void)barometer_app_sleep_motor();
            return err;
        }
    }

    esp_err_t sleep_err = barometer_app_sleep_motor();
    if (sleep_err != ESP_OK) {
        /* FR-01: a standby failure during homing leaves the position unknown. */
        return sleep_err;
    }

    s_current_step = 0;
    s_position_known = true;
    ESP_LOGI(TAG, "Homing complete; needle at mechanical stop (step 0)");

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
    int32_t remaining = (delta > 0) ? delta : -delta;

    while (remaining > 0) {
        err = hal_stepper_step(direction);
        if (err != ESP_OK) {
            /* FR-04/ER-02: a failed step invalidates the tracked position. */
            ESP_LOGE(TAG, "Motor step failed (err %d); position unknown until re-homed",
                     (int)err);
            s_position_known = false;
            (void)barometer_app_sleep_motor();
            return err;
        }

        s_current_step += direction;
        --remaining;
    }

    /* FR-05: the position stays known after successful steps even if standby
     * fails; the failure is still reported. */
    return barometer_app_sleep_motor();
}
