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
 * Legacy host-tested homing proposal: drives toward the mechanical stop and
 * establishes step 0 at the stop. This does not implement the current FR-01
 * requirement to back off by 5 degrees.
 *
 * Do not enable this for hardware operation. The normal stepper HAL remains
 * disabled until a validated homing procedure replaces this proposal. On any
 * step or standby failure the position remains unknown and the error is
 * returned.
 */
esp_err_t barometer_app_home(void);

/*
 * Reads one pressure sample and updates the needle.
 *
 * Returns the sensor error on a failed read (no movement, position kept),
 * ESP_ERR_INVALID_ARG for a non-finite reading, ESP_ERR_INVALID_STATE when
 * the position is unknown, and otherwise the result of the movement. Within
 * the 2-step deadband no movement is commanded. After movement the driver is
 * put in standby; a standby failure is returned even though the position
 * remains known.
 */
esp_err_t barometer_app_process_sample(void);

/* True when the needle position is known (homing succeeded and no motion
 * failure occurred since). */
bool barometer_app_position_known(void);

/* The tracked needle position in steps; meaningful only while the position
 * is known. */
int32_t barometer_app_current_step(void);
