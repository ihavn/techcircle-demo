#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "esp_err.h"
#include "fake_hal_stepper.h"
#include "freertos/task.h"
#include "unity.h"

#ifndef F_GETFL
#define F_GETFL 3
#define F_SETFL 4
#define O_NONBLOCK 0x800
#endif

static const char *serial_input;
static const char *serial_after_idle;
static unsigned int serial_idle_reads;

static ssize_t test_serial_read(int fd, void *buffer, size_t count)
{
    (void)fd;
    if (count == 0U) {
        return 0;
    }
    if (*serial_input == '\0') {
        if (serial_idle_reads > 0U) {
            --serial_idle_reads;
            errno = EAGAIN;
            return -1;
        }
        serial_input = serial_after_idle;
        if (*serial_input == '\0') {
            return 0;
        }
    }
    *(char *)buffer = *serial_input++;
    return 1;
}

static int test_fcntl(int fd, int command, ...)
{
    (void)fd;
    (void)command;
    return 0;
}

static const char *esp_err_to_name(esp_err_t err)
{
    (void)err;
    return "test error";
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

#define BAROMETER_COMMISSIONING
#define read test_serial_read
#define fcntl test_fcntl
#include "../../main/main.c"
#undef fcntl
#undef read

void setUp(void)
{
    fake_hal_stepper_reset();
    serial_input = "";
    serial_after_idle = "";
    serial_idle_reads = 0U;
}

void tearDown(void)
{
}

void test_single_and_batch_commands_use_requested_direction(void)
{
    serial_input = "step+\nstep+10\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(11, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(11, fake_hal_stepper_net_steps());

    fake_hal_stepper_reset();
    serial_input = "step-\nstep-10\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(11, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-11, fake_hal_stepper_net_steps());
}

void test_removed_and_overlong_commands_do_not_move(void)
{
    serial_input = "home-\nstep-100000\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
}

void test_step_failure_stops_batch_and_attempts_standby(void)
{
    fake_hal_stepper_fail_step_at(3, ESP_FAIL);
    serial_input = "step-10\nstep+\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(3, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-2, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_home_trial_sweeps_then_backs_off(void)
{
    serial_input = "home-test\n";
    serial_idle_reads = 1065U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1065, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1035, fake_hal_stepper_net_steps());
}

void test_serial_input_aborts_trial_before_backoff(void)
{
    serial_input = "home-test\n";
    serial_idle_reads = 2U;
    serial_after_idle = "x\nstep+\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(2, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-2, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_trailing_line_endings_do_not_abort_trial(void)
{
    serial_input = "home-test\r\n\r\n\n";
    serial_idle_reads = 1065U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1065, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1035, fake_hal_stepper_net_steps());
}

void test_abort_after_line_endings_stops_before_first_step(void)
{
    serial_input = "home-test\n\r\nx\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_trial_input_closure_stops_motion(void)
{
    serial_input = "home-test\n";
    serial_idle_reads = 1U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_backoff_failure_stops_trial_and_attempts_standby(void)
{
    fake_hal_stepper_fail_step_at(1053, ESP_FAIL);
    serial_input = "home-test\n";
    serial_idle_reads = 1065U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1053, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1048, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(2, fake_hal_stepper_sleep_calls());
}

void test_combined_trial_homes_then_moves_900_clockwise_steps(void)
{
    serial_input = "home-300\r\n\n";
    serial_idle_reads = 1965U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1965, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-135, fake_hal_stepper_net_steps());
}

void test_combined_trial_abort_during_range_stops_further_steps(void)
{
    serial_input = "home-300\n";
    serial_idle_reads = 1070U;
    serial_after_idle = "x\n";
    app_main();

    TEST_ASSERT_EQUAL_INT32(1070, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1030, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(3, fake_hal_stepper_sleep_calls());
}

void test_combined_trial_backoff_failure_prevents_range_motion(void)
{
    fake_hal_stepper_fail_step_at(1053, ESP_FAIL);
    serial_input = "home-300\n";
    serial_idle_reads = 1965U;
    app_main();

    TEST_ASSERT_EQUAL_INT32(1053, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1048, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(2, fake_hal_stepper_sleep_calls());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_single_and_batch_commands_use_requested_direction);
    RUN_TEST(test_removed_and_overlong_commands_do_not_move);
    RUN_TEST(test_step_failure_stops_batch_and_attempts_standby);
    RUN_TEST(test_home_trial_sweeps_then_backs_off);
    RUN_TEST(test_serial_input_aborts_trial_before_backoff);
    RUN_TEST(test_trailing_line_endings_do_not_abort_trial);
    RUN_TEST(test_abort_after_line_endings_stops_before_first_step);
    RUN_TEST(test_trial_input_closure_stops_motion);
    RUN_TEST(test_backoff_failure_stops_trial_and_attempts_standby);
    RUN_TEST(test_combined_trial_homes_then_moves_900_clockwise_steps);
    RUN_TEST(test_combined_trial_abort_during_range_stops_further_steps);
    RUN_TEST(test_combined_trial_backoff_failure_prevents_range_motion);
    return UNITY_END();
}
