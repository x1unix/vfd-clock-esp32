#pragma once
#include <cstdint>
#include <sys/time.h>
#include "timer.h"
#include "vfd.h"

enum class SlideState : uint8_t {
  Date = 0,
  Temperature = 1,
};

constexpr uint8_t CLOCK_SET = 0x1;
constexpr uint8_t CLOCK_ERR = 0x2;

struct NotificationState;

using Painter = NotificationState(Timer* t, vfd::Display& d, NotificationState state);

struct NotificationState {
  Painter* painter;   // handler to render notification frame. Returns state with next renderer.
  char* messagePtr;   // pointer to message string. not null terminated.
  size_t messageLen;  // length. Used instead of null terminator.
  size_t offset;      // If message is longer that display cell count, indicated skipped chars count.
  bool isStatic;      // whether message is not on heap
};

struct State {
  NotificationState notification;
  SlideState slide;
  bool isLedOn;
  bool repaintWatchScreen;

  // TODO: store timezone data set by BLE
  uint8_t clockState;
  tm time;
  uint32_t hours;
  uint32_t minutes;

  float humidity;
  float temperature;

  bool isDisplayingNotification();

  /**
   * Reset notification state and cleanup resources.
   */
  void cleanNotification();

  /**
   * Marks time and date as configured.
   *
   * Called when time was updated via BLE.
   */
  void configureTime(tm newTime);

  /**
   * Updates time state from system time.
   *
   * Returns whether the screen should be repainted.
   * Called by clock update task.
   */
  bool updateTime(tm newTime);
};
