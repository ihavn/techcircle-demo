#include "barometer_scaling.h"

#include <math.h>
#include <stddef.h>

barometer_scaling_result_t barometer_pressure_to_step(float pressure_hpa,
                                                      int32_t *target_step)
{
    if (target_step == NULL || !isfinite(pressure_hpa)) {
        return BAROMETER_SCALING_INVALID_ARGUMENT;
    }

    if (pressure_hpa <= 960.0f) {
        *target_step = 0;
    } else if (pressure_hpa >= 1040.0f) {
        *target_step = 900;
    } else {
        *target_step = (int32_t)((pressure_hpa - 960.0f) * 11.25f);
    }

    return BAROMETER_SCALING_OK;
}
