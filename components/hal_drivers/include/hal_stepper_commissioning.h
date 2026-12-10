#ifndef HAL_STEPPER_COMMISSIONING_H
#define HAL_STEPPER_COMMISSIONING_H

#include "hal_stepper.h"

/**
 * @file hal_stepper_commissioning.h
 * @brief Supervised commissioning interface for bounded stepper moves.
 */

/**
 * @brief Execute a supervised commissioning move.
 *
 * Holds the coils between transitions, ramps both ends of a bounded move,
 * and attempts standby on completion, callback failure, or motion failure.
 * Does not establish or verify physical position.
 *
 * @param[in] direction +1 for clockwise or -1 for counterclockwise.
 * @param[in] steps Number of step transitions to request.
 * @param[in] check_abort Optional callback that returns ESP_OK to continue;
 *                        other values stop the move.
 *
 * @return ESP_OK on success, or an ESP-IDF, validation, abort, or HAL error.
 */
esp_err_t hal_stepper_commissioning_move(int8_t direction, uint32_t steps,
                                       esp_err_t (*check_abort)(void));

#endif
