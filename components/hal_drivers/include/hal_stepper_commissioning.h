#ifndef HAL_STEPPER_COMMISSIONING_H
#define HAL_STEPPER_COMMISSIONING_H

#include "hal_stepper.h"

/* Commissioning only. The optional callback returns ESP_OK to continue.
 * Holds the coils between transitions, ramps both ends of a bounded move,
 * and attempts standby on completion, callback failure, or motion failure.
 * Does not establish or verify physical position. */
esp_err_t hal_stepper_commissioning_move(int8_t direction, uint32_t steps,
                                       esp_err_t (*check_abort)(void));

#endif
