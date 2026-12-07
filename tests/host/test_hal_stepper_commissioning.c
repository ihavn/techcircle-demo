#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "freertos/task.h"
#include "hal_stepper.h"
#include "unity.h"

static uint32_t levels[33];
static unsigned int energized_count;
static unsigned int coil_changes_while_energized;
static unsigned int invalid_configuration;
static TickType_t delay_ticks;
static uint32_t levels_during_delay[33];

esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level)
{
    if (pin != GPIO_NUM_32 && levels[GPIO_NUM_32] != 0) {
        ++coil_changes_while_energized;
    }
    if (pin == GPIO_NUM_32 && level != 0) {
        ++energized_count;
    }
    levels[pin] = level;
    return ESP_OK;
}

esp_err_t gpio_config(const gpio_config_t *config)
{
    if (config->mode != GPIO_MODE_OUTPUT || levels[GPIO_NUM_32] != 0) {
        ++invalid_configuration;
    }
    return ESP_OK;
}

void vTaskDelay(TickType_t ticks)
{
    delay_ticks = ticks;
    memcpy(levels_during_delay, levels, sizeof(levels));
}

void setUp(void)
{
    memset(levels, 0, sizeof(levels));
    memset(levels_during_delay, 0, sizeof(levels_during_delay));
    energized_count = 0;
    coil_changes_while_energized = 0;
    invalid_configuration = 0;
    delay_ticks = 0;
}

void tearDown(void)
{
}

void test_uninitialized_and_invalid_commands_do_not_energize(void)
{
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_step(1));
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, hal_stepper_sleep());
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, hal_stepper_step(0));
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
    TEST_ASSERT_EQUAL_UINT32(11, delay_ticks);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_32]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_25]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_26]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_27]);
    TEST_ASSERT_EQUAL_UINT32(0, levels[GPIO_NUM_14]);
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

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_uninitialized_and_invalid_commands_do_not_energize);
    RUN_TEST(test_initialization_and_single_command_return_to_standby);
    RUN_TEST(test_reverse_command_selects_previous_phase_and_sleeps);
    return UNITY_END();
}
