#pragma once

/* Control interface for the host fake of hal_bme680.h. */

#include "esp_err.h"

/* Restores defaults: init succeeds, reads succeed with 1000.0 hPa. */
void fake_hal_bme680_reset(void);

/* Sets the result of the next hal_bme680_read_pressure() calls. On an error
 * result the output argument is left unchanged, like the real driver. */
void fake_hal_bme680_set_read_result(esp_err_t err, float pressure_hpa);

/* Sets the result of hal_bme680_init(). */
void fake_hal_bme680_set_init_result(esp_err_t err);
