#ifndef HAL_STEPPER_H
#define HAL_STEPPER_H

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the TB6612FNG stepper driver outputs.
 *
 * The normal firmware uses a placeholder that returns ESP_ERR_NOT_SUPPORTED.
 * The separate commissioning build initializes the outputs in standby.
 *
 * @return ESP_OK on success, ESP_ERR_NOT_SUPPORTED while the driver is
 *         not commissioned, otherwise a driver error code.
 */
esp_err_t hal_stepper_init(void);

/**
 * @brief Execute one step transition in the given direction.
 *
 * In the commissioning build, energizes the selected phase for approximately
 * 19 ms (plus tick/scheduling overhead) before returning to standby. This
 * commissioning timing is pending hardware validation. Initial alignment can
 * move the pointer by more than one transition, and actual movement is not
 * yet validated.
 *
 * @param[in] direction +1 or -1; the mapping of sign to needle direction
 *            requires hardware validation.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for any other direction
 *         value, ESP_ERR_INVALID_STATE if the driver is not initialized,
 *         otherwise a driver error code.
 */
esp_err_t hal_stepper_step(int8_t direction);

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
