#pragma once

#include <stdint.h>

/**
 * @file barometer_scaling.h
 * @brief Pressure-to-step conversion for the barometer application.
 */

/**
 * @brief Result values returned by the pressure scaling API.
 */
typedef enum {
    /** Pressure conversion succeeded. */
    BAROMETER_SCALING_OK = 0,
    /** Pressure or target-step output argument is invalid. */
    BAROMETER_SCALING_INVALID_ARGUMENT,
} barometer_scaling_result_t;

/**
 * @brief Convert pressure to a needle position in step transitions.
 *
 * Converts 960-1040 hPa to 0-900 transitions using the bench-accepted scale.
 * On an invalid argument, @p target_step is not modified. The caller must
 * report the error and must not command motion.
 *
 * @param[in] pressure_hpa Station pressure in hectopascal.
 * @param[out] target_step Calculated transition position.
 *
 * @return BAROMETER_SCALING_OK on success, or
 *         BAROMETER_SCALING_INVALID_ARGUMENT for invalid input.
 */
barometer_scaling_result_t barometer_pressure_to_step(float pressure_hpa,
                                                      int32_t *target_step);
