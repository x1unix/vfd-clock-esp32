#pragma once
#include <cstdint>
#include <sys/time.h>

enum class SlideState : uint8_t {
  Date = 0,
  Temperature = 1,
};

constexpr uint8_t CLOCK_SET = 0x1;
constexpr uint8_t CLOCK_ERR = 0x2;

struct State {
  SlideState slide;
  bool isLedOn;
  bool isInitialized;

  // TODO: store timezone data set by BLE
  uint8_t clockState;
  timeval time;
  uint32_t hours;
  uint32_t minutes;

  float humidity;
  float temperature;

  bool updateHours(uint32_t newVal);
  bool updateMinutes(uint32_t newVal);
};
