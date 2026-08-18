#pragma once
#include <cstdint>

/**
 * Helper class to read 8-bit analog values from potentiometers, sliders, etc.
 *
 * Implements debouncing and hysteresis.
 */
class AnalogReader8 {
private:
  uint8_t m_pin;
  uint8_t m_hysteresis;
  uint8_t m_prevValue;
  uint32_t m_prevMillis;
  uint32_t m_interval;
public:
  AnalogReader8(uint8_t pin, uint8_t hysteresis, uint32_t interval);
  uint8_t setup();
  bool changed();
  uint8_t read();
};
