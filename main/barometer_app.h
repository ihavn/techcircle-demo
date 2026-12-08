#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/*
 * Barometer needle application logic (position tracking, homing, deadband,
 * movement). Uses only the HAL interfaces; no hardware headers.
 */

/*
 * Resets the application state: the needle position becomes unknown and
 * movement is inhibited until barometer_app_home() succeeds.
 */
void barometer_app_reset(void);

/*
 * Drives 1050 transitions counterclockwise toward the stop, then backs off
 * 15 clockwise transitions to establish step 0 (960.0 hPa).
 *
 * Uses the bench-accepted open-loop procedure; there is no position feedback.
 * The final coil phase remains energized after success. Any move failure
 * attempts standby, leaves the position unknown and returns the error.
 */
esp_err_t barometer_app_home(void);

/*
 * Reads one pressure sample and updates the needle.
 *
 * Returns the sensor error on a failed read (no movement, position kept),
 * ESP_ERR_INVALID_ARG for a non-finite reading, ESP_ERR_INVALID_STATE when
 * the position is unknown, and otherwise the result of the movement. Within
 * the 2-step deadband no movement is commanded. Successful movement retains
 * the final coil phase energized; skipped or failed sensor readings do not
 * release it. A motion failure invalidates the position and attempts standby.
 */
esp_err_t barometer_app_process_sample(void);

/* True when the needle position is known (homing succeeded and no motion
 * failure occurred since). */
bool barometer_app_position_known(void);

/* The tracked needle position in steps; meaningful only while the position
 * is known. */
int32_t barometer_app_current_step(void);
