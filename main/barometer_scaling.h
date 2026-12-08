#pragma once

#include <stdint.h>

typedef enum {
    BAROMETER_SCALING_OK = 0,
    BAROMETER_SCALING_INVALID_ARGUMENT,
} barometer_scaling_result_t;

/*
 * Converts 960-1040 hPa to 0-900 transitions using the bench-accepted scale.
 * On an invalid argument, the output is not modified; the caller must report
 * the error and must not command motion.
 */
barometer_scaling_result_t barometer_pressure_to_step(float pressure_hpa,
                                                      int32_t *target_step);
