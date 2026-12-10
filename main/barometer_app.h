#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * @file barometer_app.h
 * @brief Barometer needle position tracking and motion application logic.
 *
 * Uses only the HAL interfaces; this module does not include hardware headers.
 */

/**
 * @brief Reset application position state.
 *
 * The needle position becomes unknown and movement is inhibited until
 * barometer_app_home() succeeds.
 */
void barometer_app_reset(void);

/**
 * @brief Establish the zero position by homing the needle.
 *
 * Drives 1050 transitions counterclockwise toward the stop, then backs off
 * 15 clockwise transitions to establish step 0 at 960.0 hPa.
 *
 * Uses the bench-accepted open-loop procedure; there is no position feedback.
 * The final coil phase remains energized after success. Any move failure
 * attempts standby, leaves the position unknown and returns the error.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF or HAL error code.
 */
esp_err_t barometer_app_home(void);

/**
 * @brief Read one pressure sample and update the needle position.
 *
 * Returns the sensor error on a failed read (no movement, position kept),
 * ESP_ERR_INVALID_ARG for a non-finite reading, ESP_ERR_INVALID_STATE when
 * the position is unknown, and otherwise the result of the movement. Within
 * the 2-step deadband no movement is commanded. Successful movement retains
 * the final coil phase energized; skipped or failed sensor readings do not
 * release it. A motion failure invalidates the position and attempts standby.
 *
 * @return ESP_OK on success or no-required-motion, sensor or motion error
 *         codes, ESP_ERR_INVALID_ARG for a non-finite reading, or
 *         ESP_ERR_INVALID_STATE when the position is unknown.
 */
esp_err_t barometer_app_process_sample(void);

/**
 * @brief Check whether the tracked needle position is known.
 *
 * @return true after successful homing and no subsequent motion failure,
 *         otherwise false.
 */
bool barometer_app_position_known(void);

/**
 * @brief Get the tracked needle position.
 *
 * The result is meaningful only while barometer_app_position_known() returns
 * true.
 *
 * @return Current needle position in step transitions.
 */
int32_t barometer_app_current_step(void);
