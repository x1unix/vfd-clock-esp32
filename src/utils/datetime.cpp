#include <array>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include "datetime.h"

namespace datetime {

namespace {

constexpr uint32_t USECS_PER_SECOND = 1000000;
constexpr uint16_t FIRST_GREGORIAN_YEAR = 1582;
constexpr uint16_t LAST_GREGORIAN_YEAR = 9999;
constexpr uint8_t ADJUST_REASON_MASK = 0x0F;

bool isLeapYear(uint16_t year) {
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

uint8_t daysInMonth(uint16_t year, uint8_t month) {
  static constexpr std::array<uint8_t, 12> DAYS = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return DAYS[month - 1];
}

bool isValidCurrentTime(const CurrentTime& value) {
  return value.year >= FIRST_GREGORIAN_YEAR && value.year <= LAST_GREGORIAN_YEAR && value.month >= 1
         && value.month <= 12 && value.day >= 1 && value.day <= daysInMonth(value.year, value.month)
         && value.hours <= 23 && value.minutes <= 59 && value.seconds <= 59 && value.dayOfWeek <= 7
         && (value.adjustReason & ~ADJUST_REASON_MASK) == 0;
}

}  // namespace

bool decodeCurrentTime(const uint8_t* value, std::size_t length, CurrentTime& result) {
  if (value == nullptr || length != CURRENT_TIME_SIZE) {
    return false;
  }

  const CurrentTime decoded = {
    .year = static_cast<uint16_t>(static_cast<uint16_t>(value[0]) | static_cast<uint16_t>(value[1]) << 8),
    .month = value[2],
    .day = value[3],
    .hours = value[4],
    .minutes = value[5],
    .seconds = value[6],
    .dayOfWeek = value[7],
    .fractions256 = value[8],
    .adjustReason = value[9],
  };
  if (!isValidCurrentTime(decoded)) {
    return false;
  }

  result = decoded;
  return true;
}

std::array<uint8_t, CURRENT_TIME_SIZE> encodeCurrentTime(const CurrentTime& value) {
  return {
    static_cast<uint8_t>(value.year & 0xFF),
    static_cast<uint8_t>(value.year >> 8),
    value.month,
    value.day,
    value.hours,
    value.minutes,
    value.seconds,
    value.dayOfWeek,
    value.fractions256,
    value.adjustReason,
  };
}

bool currentTimeToTimeval(const CurrentTime& value, timeval& result) {
  if (!isValidCurrentTime(value)) {
    return false;
  }

  tm calendarTime = {};
  calendarTime.tm_year = value.year - 1900;
  calendarTime.tm_mon = value.month - 1;
  calendarTime.tm_mday = value.day;
  calendarTime.tm_hour = value.hours;
  calendarTime.tm_min = value.minutes;
  calendarTime.tm_sec = value.seconds;
  calendarTime.tm_isdst = 0;

  const time_t timestamp = mktime(&calendarTime);

  // mktime() normalizes its input. Reject conversions that changed the requested wall time.
  if (calendarTime.tm_year != value.year - 1900 || calendarTime.tm_mon != value.month - 1
      || calendarTime.tm_mday != value.day || calendarTime.tm_hour != value.hours
      || calendarTime.tm_min != value.minutes || calendarTime.tm_sec != value.seconds) {
    return false;
  }

  result = {
    .tv_sec = timestamp,
    .tv_usec = static_cast<suseconds_t>(static_cast<uint32_t>(value.fractions256) * USECS_PER_SECOND / 256),
  };
  return true;
}

bool timevalToCurrentTime(const timeval& value, uint8_t adjustReason, CurrentTime& result) {
  if ((adjustReason & ~ADJUST_REASON_MASK) != 0) {
    return false;
  }

  tm calendarTime = {};
  if (localtime_r(&value.tv_sec, &calendarTime) == nullptr) {
    return false;
  }

  result = {
    .year = static_cast<uint16_t>(calendarTime.tm_year + 1900),
    .month = static_cast<uint8_t>(calendarTime.tm_mon + 1),
    .day = static_cast<uint8_t>(calendarTime.tm_mday),
    .hours = static_cast<uint8_t>(calendarTime.tm_hour),
    .minutes = static_cast<uint8_t>(calendarTime.tm_min),
    .seconds = static_cast<uint8_t>(calendarTime.tm_sec),
    .dayOfWeek = static_cast<uint8_t>(calendarTime.tm_wday == 0 ? 7 : calendarTime.tm_wday),
    .fractions256 = static_cast<uint8_t>(static_cast<uint64_t>(value.tv_usec) * 256 / USECS_PER_SECOND),
    .adjustReason = adjustReason,
  };
  return isValidCurrentTime(result);
}

}  // namespace datetime
