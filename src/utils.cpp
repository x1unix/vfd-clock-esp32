#include "utils.h"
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

bool formatTemp(float temperature, char *buffer) {
  if (!std::isfinite(temperature) || temperature < -40.0f || temperature > 80.0f) {
    buffer[0] = ' ';
    buffer[1] = '-';
    buffer[2] = '-';
    buffer[3] = '.';
    buffer[4] = '-';
    buffer[5] = '\0';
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
  buffer[5] = '\0';
  return true;
}
