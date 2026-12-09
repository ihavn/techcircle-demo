#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "freertos/task.h"
#include "hal_stepper.h"
#include "hal_stepper_commissioning.h"
#include "unity.h"

static uint32_t levels[33];
static unsigned int energized_count;
static unsigned int standby_low_count;
static unsigned int coil_changes_while_energized;
static unsigned int invalid_configuration;
static TickType_t delay_ticks;
static uint32_t levels_during_delay[33];
static TickType_t move_delays[1100];
static uint32_t delay_count;
static uint32_t unpowered_delays;
static uint32_t abort_after;
static esp_err_t gpio_set_level_result;
static esp_err_t gpio_config_result;

esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level)
{
    if (gpio_set_level_result != ESP_OK) {
        esp_err_t result = gpio_set_level_result;
        gpio_set_level_result = ESP_OK;
        return result;
    }
    if (pin != GPIO_NUM_32 && levels[GPIO_NUM_32] != 0) {
        ++coil_changes_while_energized;
    }
    if (pin == GPIO_NUM_32 && level != 0) {
        ++energized_count;
    } else if (pin == GPIO_NUM_32) {
        ++standby_low_count;
    }
    levels[pin] = level;
    return ESP_OK;
}

esp_err_t gpio_config(const gpio_config_t *config)
{
    if (gpio_config_result != ESP_OK) {
        esp_err_t result = gpio_config_result;
        gpio_config_result = ESP_OK;
        return result;
    }
    if (config->mode != GPIO_MODE_OUTPUT || levels[GPIO_NUM_32] != 0) {
        ++invalid_configuration;
    }
    return ESP_OK;
}

void vTaskDelay(TickType_t ticks)
{
    delay_ticks = ticks;
    memcpy(levels_during_delay, levels, sizeof(levels));
    if (delay_count < 1100U) {
        move_delays[delay_count] = ticks;
    }
    ++delay_count;
    if (levels[GPIO_NUM_32] == 0U) {
        ++unpowered_delays;
    }
}

void setUp(void)
{
    memset(levels, 0, sizeof(levels));
    memset(levels_during_delay, 0, sizeof(levels_during_delay));
    energized_count = 0;
    standby_low_count = 0;
    coil_changes_while_energized = 0;
    invalid_configuration = 0;
    delay_ticks = 0;
    delay_count = 0U;
    unpowered_delays = 0U;
    abort_after = 0U;
    gpio_set_level_result = ESP_OK;
    gpio_config_result = ESP_OK;
}

void tearDown(void)
{
}

void test_uninitialized_and_invalid_commands_do_not_energize(void)
{
    uint32_t completed_steps = 123U;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_step(1));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_sleep());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_step(0));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE,
                      hal_stepper_commissioning_move(1, 10U, NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_move(1, 10U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(0, completed_steps);
    TEST_ASSERT_EQUAL_UINT(0, energized_count);
}

void test_initialization_and_single_command_return_to_standby(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    TEST_ASSERT_EQUAL_UINT(0, invalid_configuration);
    TEST_ASSERT_EQUAL_UINT(0, energized_count);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);

    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_step(1));
    TEST_ASSERT_EQUAL_UINT(1, energized_count);
    TEST_ASSERT_EQUAL_UINT(0, coil_changes_while_energized);
    TEST_ASSERT_EQUAL_UINT32(1, levels_during_delay[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(1, levels_during_delay[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_14]);
    TEST_ASSERT_EQUAL_UINT32(20, delay_ticks);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);
}

void test_gpio_failures_are_reported_and_leave_stepper_uninitialized(void)
{
    gpio_config_result = ESP_FAIL;
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_stepper_init());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_sleep());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_step(1));

    gpio_set_level_result = ESP_FAIL;
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_stepper_init());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_sleep());

    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    gpio_set_level_result = ESP_FAIL;
    uint32_t completed_steps = 123U;
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_stepper_move(1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(0, completed_steps);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
}

void test_reinitialization_sets_standby_before_configuring_outputs(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    uint32_t completed_steps;
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);

    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    TEST_ASSERT_EQUAL_UINT(0, invalid_configuration);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
}

void test_single_step_gpio_failure_attempts_standby(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    uint32_t completed_steps;
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);

    gpio_set_level_result = ESP_FAIL;
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_stepper_step(1));
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
}

void test_reverse_command_selects_previous_phase_and_sleeps(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_step(-1));
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(1, levels_during_delay[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels_during_delay[GPIO_NUM_14]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT(0, coil_changes_while_energized);
}

static esp_err_t abort_move(void)
{
    return delay_count >= abort_after ? ESP_ERR_INVALID_STATE : ESP_OK;
}

void test_bounded_move_holds_power_and_ramps_both_ends(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    unsigned int standby_before = standby_low_count;
    uint32_t completed_steps = 0U;
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 900U, &completed_steps));

    TEST_ASSERT_EQUAL_UINT32(900, completed_steps);
    TEST_ASSERT_EQUAL_UINT(standby_before, standby_low_count);
    TEST_ASSERT_EQUAL_UINT32(900, delay_count);
    TEST_ASSERT_EQUAL_UINT32(0, unpowered_delays);
    TEST_ASSERT_EQUAL_UINT32(20, move_delays[0]);
    TEST_ASSERT_EQUAL_UINT32(4, move_delays[16]);
    TEST_ASSERT_EQUAL_UINT32(4, move_delays[450]);
    TEST_ASSERT_EQUAL_UINT32(4, move_delays[835]);
    TEST_ASSERT_TRUE(move_delays[836] > 4U);
    TEST_ASSERT_EQUAL_UINT32(20, move_delays[899]);
    uint32_t acceleration_ticks = move_delays[0];
    for (uint32_t i = 1U; i <= 450U; ++i) {
        TEST_ASSERT_TRUE(move_delays[i] <= move_delays[i - 1U]);
        TEST_ASSERT_TRUE(move_delays[899U - i] <= move_delays[900U - i]);
        if (i < 16U) {
            acceleration_ticks += move_delays[i];
        }
    }
    TEST_ASSERT_TRUE(acceleration_ticks <= 250U);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);
}

void test_consecutive_normal_moves_hold_the_exact_final_phase(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    unsigned int standby_before = standby_low_count;
    uint32_t completed_steps;
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);

    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_14]);
    TEST_ASSERT_EQUAL_UINT(standby_before, standby_low_count);
    TEST_ASSERT_EQUAL_UINT32(2, delay_count);
    TEST_ASSERT_EQUAL_UINT32(0, unpowered_delays);
}

void test_sleep_releases_a_held_phase_and_resume_preserves_sequence(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    uint32_t completed_steps;
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(1, 2U, &completed_steps));
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_sleep());
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);

    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_move(-1, 1U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(1, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);
}

void test_short_reverse_move_decelerates_without_reaching_cruise(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_commissioning_move(-1, 15U, NULL));

    TEST_ASSERT_EQUAL_UINT32(15, delay_count);
    TEST_ASSERT_EQUAL_UINT32(20, move_delays[0]);
    TEST_ASSERT_TRUE(move_delays[7] > 4U);
    TEST_ASSERT_TRUE(move_delays[7] < move_delays[0]);
    TEST_ASSERT_EQUAL_UINT32(move_delays[0], move_delays[14]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
}

void test_abort_releases_coils_and_next_move_starts_slowly(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    abort_after = 80U;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE,
                      hal_stepper_commissioning_move(1, 900U, abort_move));
    TEST_ASSERT_EQUAL_UINT32(80, delay_count);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_commissioning_move(-1, 1U, NULL));
    TEST_ASSERT_EQUAL_UINT32(20, delay_ticks);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
}

void test_invalid_bounded_moves_do_not_energize(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, hal_stepper_init());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_commissioning_move(0, 10U, NULL));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_commissioning_move(1, 0U, NULL));
    uint32_t completed_steps = 123U;
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_move(1, 0U, &completed_steps));
    TEST_ASSERT_EQUAL_UINT32(0, completed_steps);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_move(0, 10U, &completed_steps));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_move(1, 10U, NULL));
    TEST_ASSERT_EQUAL_UINT32(0, delay_count);
    TEST_ASSERT_EQUAL_UINT(0, energized_count);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_uninitialized_and_invalid_commands_do_not_energize);
    RUN_TEST(test_initialization_and_single_command_return_to_standby);
    RUN_TEST(test_gpio_failures_are_reported_and_leave_stepper_uninitialized);
    RUN_TEST(test_reinitialization_sets_standby_before_configuring_outputs);
    RUN_TEST(test_single_step_gpio_failure_attempts_standby);
    RUN_TEST(test_reverse_command_selects_previous_phase_and_sleeps);
    RUN_TEST(test_bounded_move_holds_power_and_ramps_both_ends);
    RUN_TEST(test_consecutive_normal_moves_hold_the_exact_final_phase);
    RUN_TEST(test_sleep_releases_a_held_phase_and_resume_preserves_sequence);
    RUN_TEST(test_short_reverse_move_decelerates_without_reaching_cruise);
    RUN_TEST(test_abort_releases_coils_and_next_move_starts_slowly);
    RUN_TEST(test_invalid_bounded_moves_do_not_energize);
    return UNITY_END();
}
