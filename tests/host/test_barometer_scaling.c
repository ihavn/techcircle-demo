#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "barometer_scaling.h"
#include "unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_scale_clamps_at_and_beyond_boundaries(void)
{
    const float pressures[] = {-FLT_MAX, 959.0f, 960.0f, 1040.0f, 1041.0f, FLT_MAX};
    const int32_t expected[] = {0, 0, 0, 900, 900, 900};

    for (size_t i = 0; i < sizeof(pressures) / sizeof(pressures[0]); ++i) {
        int32_t target = -1;
        TEST_ASSERT_EQUAL(BAROMETER_SCALING_OK,
                          barometer_pressure_to_step(pressures[i], &target));
        TEST_ASSERT_EQUAL_INT32(expected[i], target);
    }
}

void test_scale_converts_and_truncates_fractional_steps(void)
{
    int32_t target = -1;

    TEST_ASSERT_EQUAL(BAROMETER_SCALING_OK, barometer_pressure_to_step(1000.0f, &target));
    TEST_ASSERT_EQUAL_INT32(450, target);
    TEST_ASSERT_EQUAL(BAROMETER_SCALING_OK, barometer_pressure_to_step(960.2f, &target));
    TEST_ASSERT_EQUAL_INT32(2, target);
    TEST_ASSERT_EQUAL(BAROMETER_SCALING_OK, barometer_pressure_to_step(1039.9f, &target));
    TEST_ASSERT_EQUAL_INT32(898, target);
}

void test_non_finite_pressure_is_rejected_without_changing_output(void)
{
    const float invalid[] = {NAN, INFINITY, -INFINITY};

    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        int32_t target = 123;
        TEST_ASSERT_EQUAL(BAROMETER_SCALING_INVALID_ARGUMENT,
                          barometer_pressure_to_step(invalid[i], &target));
        TEST_ASSERT_EQUAL_INT32(123, target);
    }
}

void test_null_output_is_rejected(void)
{
    TEST_ASSERT_EQUAL(BAROMETER_SCALING_INVALID_ARGUMENT,
                      barometer_pressure_to_step(1000.0f, NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_scale_clamps_at_and_beyond_boundaries);
    RUN_TEST(test_scale_converts_and_truncates_fractional_steps);
    RUN_TEST(test_non_finite_pressure_is_rejected_without_changing_output);
    RUN_TEST(test_null_output_is_rejected);
    return UNITY_END();
}
