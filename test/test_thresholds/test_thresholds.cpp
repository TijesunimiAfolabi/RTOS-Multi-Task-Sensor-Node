#include <unity.h>
#include "sensor_math.h"

void setUp() {}
void tearDown() {}

void test_adc_scaling_endpoints() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, adc_raw_to_voltage(0));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.65f, adc_raw_to_voltage(2047));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.3f, adc_raw_to_voltage(4095));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.3f, adc_raw_to_voltage(5000)); // clamped
}

void test_threshold_ok() {
  TEST_ASSERT_EQUAL(
    static_cast<int>(FaultState::OK),
    static_cast<int>(evaluate_threshold(1.50f, 0.20f, 3.10f, true))
  );
}

void test_threshold_low_and_high() {
  TEST_ASSERT_EQUAL(
    static_cast<int>(FaultState::LOW_LIMIT),
    static_cast<int>(evaluate_threshold(0.10f, 0.20f, 3.10f, true))
  );
  TEST_ASSERT_EQUAL(
    static_cast<int>(FaultState::HIGH_LIMIT),
    static_cast<int>(evaluate_threshold(3.25f, 0.20f, 3.10f, true))
  );
}

void test_threshold_invalid_reading() {
  TEST_ASSERT_EQUAL(
    static_cast<int>(FaultState::INVALID_READING),
    static_cast<int>(evaluate_threshold(1.50f, 0.20f, 3.10f, false))
  );
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_adc_scaling_endpoints);
  RUN_TEST(test_threshold_ok);
  RUN_TEST(test_threshold_low_and_high);
  RUN_TEST(test_threshold_invalid_reading);
  return UNITY_END();
}