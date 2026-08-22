#pragma once
#include <cstdint>

/**
 * Helper class to read a debounced digital button state.
 *
 * `changed()` must be polled regularly. A new state is published only after
 * the input has remained stable for the configured debounce interval.
 */
class ButtonReader {
private:
  uint8_t m_pin;
  bool m_value;
  bool m_candidateValue;
  uint32_t m_candidateMillis;
  uint32_t m_interval;

public:
  ButtonReader(uint8_t pin, uint32_t interval);
  bool setup();
  bool changed();
  bool read();
};
