#pragma once

/* Control interface for the host fake of hal_stepper.h. */

#include <stdint.h>

#include "esp_err.h"

/* Restores defaults: all calls succeed, counters cleared. */
void fake_hal_stepper_reset(void);

/* Makes the Nth (1-based) hal_stepper_step() call fail with err; 0 disables
 * the injected failure. Later calls succeed again. */
void fake_hal_stepper_fail_step_at(int32_t call_number, esp_err_t err);

/* Sets the result of hal_stepper_sleep(). */
void fake_hal_stepper_set_sleep_result(esp_err_t err);

/* Makes the Nth standby call fail; other standby calls succeed. */
void fake_hal_stepper_fail_sleep_at(int32_t call_number, esp_err_t err);

/* Number of hal_stepper_step() calls since the last reset. */
int32_t fake_hal_stepper_step_calls(void);

/* Sum of the directions of all successful step calls since the last reset. */
int32_t fake_hal_stepper_net_steps(void);

/* Number of hal_stepper_sleep() calls since the last reset. */
int32_t fake_hal_stepper_sleep_calls(void);
