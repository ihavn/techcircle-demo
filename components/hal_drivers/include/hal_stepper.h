#ifndef HAL_STEPPER_H
#define HAL_STEPPER_H

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file hal_stepper.h
 * @brief Hardware abstraction interface for the TB6612FNG stepper driver.
 */

/**
 * @brief Initialize the TB6612FNG stepper driver outputs.
 *
 * Initializes the outputs in standby in both firmware environments.
 *
 * @return ESP_OK on success, otherwise a driver error code.
 */
esp_err_t hal_stepper_init(void);

/**
 * @brief Execute one step transition in the given direction.
 *
 * Energizes the selected phase for approximately
 * 19 ms (plus tick/scheduling overhead) before returning to standby. This
 * timing uses the bench-accepted drive sequence. Initial alignment can move
 * the pointer by more than one transition. A reported motion failure attempts
 * standby; a separately logged standby error does not replace it.
 *
 * @param[in] direction +1 for clockwise or -1 for counterclockwise on the
 *            bench-accepted wiring.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for any other direction
 *         value, ESP_ERR_INVALID_STATE if the driver is not initialized,
 *         otherwise a driver error code.
 */
esp_err_t hal_stepper_step(int8_t direction);

/**
 * @brief Execute a bounded move with acceleration and deceleration.
 *
 * Holds the final coil phase energized after success, including between moves.
 * Does not advance or realign the phase to provide holding torque.
 * Call hal_stepper_sleep() explicitly to release it. A reported motion failure
 * attempts standby; a separately logged standby error does not replace it.
 * The required completed_steps output counts successfully issued transitions,
 * not independently measured physical movement. It is zeroed before validation.
 * On ESP_OK all requested transitions completed and the final phase is held.
 * Invalid arguments or an uninitialized driver leave the outputs unchanged.
 * Continuous holding current, temperature and vibration resistance require
 * hardware validation; there is no automatic thermal cutoff.
 *
 * @param[in] direction +1 for clockwise or -1 for counterclockwise on the
 *            bench-accepted wiring.
 * @param[in] steps Number of step transitions to execute.
 * @param[out] completed_steps Number of transitions successfully issued.
 *
 * @return ESP_ERR_INVALID_ARG for invalid direction, zero steps or null output,
 *         ESP_ERR_INVALID_STATE before initialization, otherwise a driver result.
 */
esp_err_t hal_stepper_move(int8_t direction, uint32_t steps, uint32_t *completed_steps);

/**
 * @brief De-energize the motor (driver standby).
 *
 * The sequence phase is retained so movement can resume consistently.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_STATE if the driver is not
 *         initialized, otherwise a driver error code. On failure the motor
 *         must not be assumed to be safely de-energized.
 */
esp_err_t hal_stepper_sleep(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_STEPPER_H */
