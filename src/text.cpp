#include "text.h"

/**
 * Formats and writes a number into a given buffer.
 * Number is padded with `pad` if it's shorter than `width`.
 *
 * Note: output is not zero-terminated. Caller is responsible to provide a buffer with enough capacity.
 */
bool renderNumber(uint32_t value, char pad, char *buffer, uint8_t width) {
  if (width == 0) {
    return false;
  }

  for (uint8_t i = 0; i < width; ++i) {
    buffer[i] = pad;
  }

  uint8_t pos = width;

  do {
    if (pos == 0) {
      for (uint8_t i = 0; i < width; ++i) {
        buffer[i] = '?';
      }
      return false;
    }

    buffer[--pos] = static_cast<char>('0' + value % 10);
    value /= 10;
  } while (value != 0);

  return true;
}

/**
 * Format temperature in format "+12.3" and write into a given buffer.
 *
 * Temperature value is padded with " " if it's less than 10.
 * 
 * Note: output is not zero-terminated.
 */
bool formatTemp(float temperature, char *buffer) {
  if (!std::isfinite(temperature) || temperature < -40.0f || temperature > 80.0f) {
    buffer[0] = ' ';
    buffer[1] = '-';
    buffer[2] = '-';
    buffer[3] = '.';
    buffer[4] = '-';
    return false;
  }

  float magnitude = temperature < 0.0f ? -temperature : temperature;
  uint16_t tenths = static_cast<uint16_t>(magnitude * 10.0f + 0.5f);
  uint16_t whole = tenths / 10;
  char sign = temperature < 0.0f ? '-' : '+';

  if (whole < 10) {
    buffer[0] = ' ';
    buffer[1] = sign;
    buffer[2] = static_cast<char>('0' + whole);
  } else {
    buffer[0] = sign;
    renderNumber(whole, ' ', buffer + 1, 2);
  }
  buffer[3] = '.';
  buffer[4] = static_cast<char>('0' + tenths % 10);
  return true;
}
