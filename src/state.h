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

struct StringRef {
  /**
   * Pointer to a string.
   */
  char* ptr;

  /**
   * String length.
   */
  size_t len;

  /**
   * Whether pointer is on heap and should be freed.
   */
  bool isOnHeap;

  /**
   * Create ref from static string.
   */
  static StringRef fromStatic(char* data);
};

enum TextAnimationType : size_t {
  None = 0,
  Static = 1,
  Scroll = 2,
};

struct NotificationState2 {
  StringRef text;
  TextAnimationType anim;
  size_t scrollOffset;
  size_t frameCount;
  bool persist;         // If true, doesn't cleanup text on end.
  uint32_t speed;       // Scroll speed or how long text is on screen if static.
  uint32_t prevMillis;  // Timer
};

struct State {
  NotificationState2 notif;
  SlideState slide;
  bool isLedOn;
  bool repaintWatchScreen;

  // TODO: store timezone data set by BLE
  uint8_t clockState;
  tm time;

  float humidity;
  float temperature;

  /**
   * Reset notification state and cleanup resources.
   */
  void cleanNotification();

  /**
   * Add text notification to display.
   */
  void dispatchNotification(StringRef ref, bool oneshot);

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
