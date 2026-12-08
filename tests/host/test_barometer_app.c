#include <math.h>
#include <stdint.h>

#include "barometer_app.h"
#include "fake_hal_bme680.h"
#include "fake_hal_stepper.h"
#include "unity.h"

void setUp(void)
{
    barometer_app_reset();
    fake_hal_bme680_reset();
    fake_hal_stepper_reset();
}

void tearDown(void)
{
}

/* Homes with everything succeeding, then clears the stepper counters so a
 * test observes only its own movement. */
static void home_successfully(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_home());
    TEST_ASSERT_TRUE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(0, barometer_app_current_step());
    fake_hal_stepper_reset();
}

void test_homing_drives_to_stop_backs_off_and_holds(void)
{
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_home());

    TEST_ASSERT_EQUAL_INT32(1065, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1035, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_sleep_calls());
    TEST_ASSERT_TRUE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(0, barometer_app_current_step());
}

void test_homing_step_failure_leaves_position_unknown(void)
{
    fake_hal_stepper_fail_step_at(10, ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_FAIL, barometer_app_home());

    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(10, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_failed_rehoming_invalidates_previous_position_and_attempts_standby(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());
    fake_hal_stepper_reset();
    fake_hal_stepper_fail_step_at(10, ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_FAIL, barometer_app_home());

    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(10, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_homing_backoff_failure_leaves_position_unknown(void)
{
    fake_hal_stepper_fail_step_at(1053, ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_FAIL, barometer_app_home());
    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(1053, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(-1048, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_homing_backoff_failure_preserves_primary_error_when_standby_fails(void)
{
    fake_hal_stepper_fail_step_at(1053, ESP_ERR_TIMEOUT);
    fake_hal_stepper_fail_sleep_at(1, ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, barometer_app_home());
    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(1053, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_homing_motion_failure_preserves_primary_error_when_standby_fails(void)
{
    fake_hal_stepper_fail_step_at(10, ESP_ERR_TIMEOUT);
    fake_hal_stepper_set_sleep_result(ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, barometer_app_home());
    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_sample_moves_needle_up_and_retains_holding(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f); /* target step 450 */

    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(450, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(450, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_sleep_calls());
    TEST_ASSERT_EQUAL_INT32(450, barometer_app_current_step());
    TEST_ASSERT_TRUE(barometer_app_position_known());
}

void test_sample_moves_needle_down(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample()); /* to step 450 */
    fake_hal_stepper_reset();

    fake_hal_bme680_set_read_result(ESP_OK, 960.0f); /* target step 0 */
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(-450, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(0, barometer_app_current_step());
}

void test_deadband_blocks_single_step_difference(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample()); /* at step 450 */
    fake_hal_stepper_reset();

    fake_hal_bme680_set_read_result(ESP_OK, 1000.1f); /* target step 451 */
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_sleep_calls());
    TEST_ASSERT_EQUAL_INT32(450, barometer_app_current_step());
}

void test_two_step_difference_moves(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample()); /* at step 450 */
    fake_hal_stepper_reset();

    fake_hal_bme680_set_read_result(ESP_OK, 1000.2f); /* target step 452 */
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(2, fake_hal_stepper_net_steps());
    TEST_ASSERT_EQUAL_INT32(452, barometer_app_current_step());
}

void test_read_failure_keeps_position_without_releasing_motor(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_ERR_TIMEOUT, 0.0f);

    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_sleep_calls());
    TEST_ASSERT_TRUE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(0, barometer_app_current_step());
}

void test_non_finite_pressure_is_rejected_without_motion(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, NAN);

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_sleep_calls());
    TEST_ASSERT_TRUE(barometer_app_position_known());
}

void test_movement_inhibited_until_homed(void)
{
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, barometer_app_process_sample());

    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
    TEST_ASSERT_FALSE(barometer_app_position_known());
}

void test_step_failure_invalidates_position_and_attempts_standby(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f); /* target step 450 */
    fake_hal_stepper_fail_step_at(5, ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_FAIL, barometer_app_process_sample());

    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(4, barometer_app_current_step()); /* 4 successful steps */
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());

    /* Movement stays inhibited until re-homed. */
    fake_hal_stepper_reset();
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, barometer_app_process_sample());
    TEST_ASSERT_EQUAL_INT32(0, fake_hal_stepper_step_calls());
}

void test_motion_failure_preserves_primary_error_when_standby_fails(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f); /* target step 450 */
    fake_hal_stepper_fail_step_at(5, ESP_ERR_TIMEOUT);
    fake_hal_stepper_set_sleep_result(ESP_FAIL);

    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, barometer_app_process_sample());

    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(4, barometer_app_current_step());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

void test_pressure_extremes_use_full_900_step_range(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1045.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());
    TEST_ASSERT_EQUAL_INT32(900, barometer_app_current_step());
    TEST_ASSERT_EQUAL_INT32(900, fake_hal_stepper_net_steps());

    fake_hal_stepper_reset();
    fake_hal_bme680_set_read_result(ESP_OK, 955.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());
    TEST_ASSERT_EQUAL_INT32(0, barometer_app_current_step());
    TEST_ASSERT_EQUAL_INT32(-900, fake_hal_stepper_net_steps());
}

void test_partial_counterclockwise_move_updates_count_then_invalidates_position(void)
{
    home_successfully();
    fake_hal_bme680_set_read_result(ESP_OK, 1000.0f);
    TEST_ASSERT_EQUAL(ESP_OK, barometer_app_process_sample());
    fake_hal_stepper_reset();
    fake_hal_stepper_fail_step_at(3, ESP_FAIL);
    fake_hal_bme680_set_read_result(ESP_OK, 960.0f);

    TEST_ASSERT_EQUAL(ESP_FAIL, barometer_app_process_sample());
    TEST_ASSERT_EQUAL_INT32(448, barometer_app_current_step());
    TEST_ASSERT_FALSE(barometer_app_position_known());
    TEST_ASSERT_EQUAL_INT32(1, fake_hal_stepper_sleep_calls());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_homing_drives_to_stop_backs_off_and_holds);
    RUN_TEST(test_homing_step_failure_leaves_position_unknown);
    RUN_TEST(test_failed_rehoming_invalidates_previous_position_and_attempts_standby);
    RUN_TEST(test_homing_backoff_failure_leaves_position_unknown);
    RUN_TEST(test_homing_backoff_failure_preserves_primary_error_when_standby_fails);
    RUN_TEST(test_homing_motion_failure_preserves_primary_error_when_standby_fails);
    RUN_TEST(test_sample_moves_needle_up_and_retains_holding);
    RUN_TEST(test_sample_moves_needle_down);
    RUN_TEST(test_deadband_blocks_single_step_difference);
    RUN_TEST(test_two_step_difference_moves);
    RUN_TEST(test_read_failure_keeps_position_without_releasing_motor);
    RUN_TEST(test_non_finite_pressure_is_rejected_without_motion);
    RUN_TEST(test_movement_inhibited_until_homed);
    RUN_TEST(test_step_failure_invalidates_position_and_attempts_standby);
    RUN_TEST(test_motion_failure_preserves_primary_error_when_standby_fails);
    RUN_TEST(test_pressure_extremes_use_full_900_step_range);
    RUN_TEST(test_partial_counterclockwise_move_updates_count_then_invalidates_position);
    return UNITY_END();
}
