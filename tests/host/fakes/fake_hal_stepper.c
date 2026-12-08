#include "fake_hal_stepper.h"

#include "hal_stepper.h"
#include "hal_stepper_commissioning.h"

#include <stdbool.h>
#include <stddef.h>

static int32_t s_step_calls;
static int32_t s_net_steps;
static int32_t s_sleep_calls;
static int32_t s_fail_step_at;
static esp_err_t s_step_fail_err;
static esp_err_t s_sleep_result;
static int32_t s_sleep_fail_at;

void fake_hal_stepper_reset(void)
{
    s_step_calls = 0;
    s_net_steps = 0;
    s_sleep_calls = 0;
    s_fail_step_at = 0;
    s_step_fail_err = ESP_OK;
    s_sleep_result = ESP_OK;
    s_sleep_fail_at = 0;
}

void fake_hal_stepper_fail_step_at(int32_t call_number, esp_err_t err)
{
    s_fail_step_at = call_number;
    s_step_fail_err = err;
}

void fake_hal_stepper_set_sleep_result(esp_err_t err)
{
    s_sleep_result = err;
    s_sleep_fail_at = 0;
}

void fake_hal_stepper_fail_sleep_at(int32_t call_number, esp_err_t err)
{
    s_sleep_fail_at = call_number;
    s_sleep_result = err;
}

int32_t fake_hal_stepper_step_calls(void)
{
    return s_step_calls;
}

int32_t fake_hal_stepper_net_steps(void)
{
    return s_net_steps;
}

int32_t fake_hal_stepper_sleep_calls(void)
{
    return s_sleep_calls;
}

esp_err_t hal_stepper_init(void)
{
    return ESP_OK;
}

esp_err_t hal_stepper_step(int8_t direction)
{
    if (direction != 1 && direction != -1) {
        return ESP_ERR_INVALID_ARG;
    }

    ++s_step_calls;

    if (s_fail_step_at != 0 && s_step_calls == s_fail_step_at) {
        return s_step_fail_err;
    }

    s_net_steps += direction;
    return ESP_OK;
}

esp_err_t hal_stepper_sleep(void)
{
    ++s_sleep_calls;
    return s_sleep_fail_at == 0 || s_sleep_calls == s_sleep_fail_at ? s_sleep_result : ESP_OK;
}

static esp_err_t fake_move(int8_t direction, uint32_t steps, uint32_t *completed_steps,
                           esp_err_t (*check_abort)(void), bool release_on_success)
{
    *completed_steps = 0U;
    esp_err_t err = ESP_OK;
    for (uint32_t step = 0U; step < steps; ++step) {
        if (check_abort != NULL) {
            err = check_abort();
            if (err != ESP_OK) {
                break;
            }
        }
        err = hal_stepper_step(direction);
        if (err != ESP_OK) {
            break;
        }
        ++*completed_steps;
    }
    if (err != ESP_OK || release_on_success) {
        esp_err_t sleep_err = hal_stepper_sleep();
        return err != ESP_OK ? err : sleep_err;
    }
    return ESP_OK;
}

esp_err_t hal_stepper_move(int8_t direction, uint32_t steps, uint32_t *completed_steps)
{
    return fake_move(direction, steps, completed_steps, NULL, false);
}

esp_err_t hal_stepper_commissioning_move(int8_t direction, uint32_t steps,
                                       esp_err_t (*check_abort)(void))
{
    uint32_t completed_steps;
    return fake_move(direction, steps, &completed_steps, check_abort, true);
}
