#ifndef HAL_BME680_H
#define HAL_BME680_H

#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file hal_bme680.h
 * @brief Hardware abstraction interface for the BME680 pressure sensor.
 */

/**
 * @brief Initialize the BME680 pressure sensor.
 *
 * Sets up the I2C bus, probes the sensor, and applies the project
 * measurement configuration (forced mode, temperature and pressure
 * oversampling x1, humidity skipped, IIR filter off, gas disabled).
 *
 * Allocation of I2C resources happens only here, during startup
 * initialization. Calling this again after a successful initialization
 * returns ESP_OK without side effects. Not thread safe; call from a
 * single task.
 *
 * @return ESP_OK on success, otherwise an error code describing the
 *         failed bus setup or sensor initialization step.
 */
esp_err_t hal_bme680_init(void);

/**
 * @brief Trigger one forced-mode measurement and read the pressure.
 *
 * Blocks for the sensor measurement duration (a few milliseconds).
 * On failure the output is left unchanged. Not thread safe; call from
 * the same task that performs all sensor access.
 *
 * @param[out] hpa Measured station pressure in hectopascal.
 *
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG if @p hpa is NULL,
 *         ESP_ERR_INVALID_STATE if the sensor is not initialized, or an
 *         error code when the measurement or readout fails.
 */
esp_err_t hal_bme680_read_pressure(float *hpa);

#ifdef __cplusplus
}
#endif

#endif /* HAL_BME680_H */
