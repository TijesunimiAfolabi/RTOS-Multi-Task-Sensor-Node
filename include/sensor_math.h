#pragma once
#include <stdint.h>

enum class FaultState : uint8_t {
  OK = 0,
  LOW_LIMIT,
  HIGH_LIMIT,
  INVALID_READING
};

inline float adc_raw_to_voltage(uint16_t raw, uint16_t max_counts = 4095, float vref = 3.3f) {
  if (raw > max_counts) {
    raw = max_counts;
  }
  return (static_cast<float>(raw) / static_cast<float>(max_counts)) * vref;
}

inline FaultState evaluate_threshold(float value, float min_limit, float max_limit, bool valid = true) {
  if (!valid) {
    return FaultState::INVALID_READING;
  }
  if (value < min_limit) {
    return FaultState::LOW_LIMIT;
  }
  if (value > max_limit) {
    return FaultState::HIGH_LIMIT;
  }
  return FaultState::OK;
}