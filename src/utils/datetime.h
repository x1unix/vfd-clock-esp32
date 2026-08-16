#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <sys/time.h>

namespace datetime {

constexpr std::size_t CURRENT_TIME_SIZE = 10;

struct CurrentTime {
  uint16_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hours;
  uint8_t minutes;
  uint8_t seconds;
  uint8_t dayOfWeek;
  uint8_t fractions256;
  uint8_t adjustReason;
};

bool decodeCurrentTime(const uint8_t* value, std::size_t length, CurrentTime& result);
std::array<uint8_t, CURRENT_TIME_SIZE> encodeCurrentTime(const CurrentTime& value);
bool currentTimeToTimeval(const CurrentTime& value, timeval& result);
bool timevalToCurrentTime(const timeval& value, uint8_t adjustReason, CurrentTime& result);

}  // namespace datetime
