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
 * Note: motor commissioning is pending (see the project specification,
 * section 5.3). Until the motor, wiring, and step behavior are validated
 * on the bench, this driver is a safe placeholder that performs no GPIO
 * access and reports ESP_ERR_NOT_SUPPORTED.
 *
 * @return ESP_OK on success, ESP_ERR_NOT_SUPPORTED while the driver is
 *         not commissioned, otherwise a driver error code.
 */
esp_err_t hal_stepper_init(void);

/**
 * @brief Execute one step transition in the given direction.
 *
 * Blocks long enough to respect the minimum coil transition time.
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
