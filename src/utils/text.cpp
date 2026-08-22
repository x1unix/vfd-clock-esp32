#include "text.h"

namespace {
constexpr const char *WEEKDAYS[] = {
  "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
};

constexpr const char *MONTHS[] = {
  "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

void copyAbbreviation(const char *source, char *destination) {
  for (uint8_t i = 0; i < 3; ++i) { destination[i] = source[i]; }
}
}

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

  for (uint8_t i = 0; i < width; ++i) { buffer[i] = pad; }

  uint8_t pos = width;

  do {
    if (pos == 0) {
      for (uint8_t i = 0; i < width; ++i) { buffer[i] = '?'; }
      return false;
    }

    buffer[--pos] = static_cast<char>('0' + value % 10);
    value /= 10;
  } while (value != 0);

  return true;
}

/**
 * Format a signed 16-bit integer as four uppercase hexadecimal digits.
 *
 * Note: output is not zero-terminated. Caller must provide space for 4 characters.
 * Returns the number of characters written.
 */
size_t i16ToHex(int16_t value, char *buffer) {
  constexpr char HEX_DIGITS[] = "0123456789ABCDEF";
  const uint16_t unsignedValue = static_cast<uint16_t>(value);

  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t shift = static_cast<uint8_t>((3 - i) * 4);
    buffer[i] = HEX_DIGITS[(unsignedValue >> shift) & 0x0F];
  }

  return 4;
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

/**
 * Format a date as " Wed 12 Aug" and write it into a given buffer.
 *
 * Note: output is not zero-terminated. Caller must provide space for SIZE_SEGMENT_WIDTH characters.
 */
bool formatDate(const tm &calendarTime, char *buffer) {
  for (size_t i = 0; i < SIZE_SEGMENT_WIDTH; ++i) { buffer[i] = ' '; }

  const bool isWeekdayValid = calendarTime.tm_wday >= 0 && calendarTime.tm_wday < 7;
  const bool isDayValid = calendarTime.tm_mday >= 1 && calendarTime.tm_mday <= 31;
  const bool isMonthValid = calendarTime.tm_mon >= 0 && calendarTime.tm_mon < 12;

  copyAbbreviation(isWeekdayValid ? WEEKDAYS[calendarTime.tm_wday] : "---", buffer + 1);

  if (isDayValid) {
    renderNumber(static_cast<uint32_t>(calendarTime.tm_mday), ' ', buffer + 5, 2);
  } else {
    buffer[5] = '-';
    buffer[6] = '-';
  }

  copyAbbreviation(isMonthValid ? MONTHS[calendarTime.tm_mon] : "---", buffer + 8);
  return isWeekdayValid && isDayValid && isMonthValid;
}
