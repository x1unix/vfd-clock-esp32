#pragma once
#include <cstdint>
#include <sys/time.h>
#include "utils/string_value.h"

enum class SlideState : uint8_t {
  Date = 0,
  Temperature = 1,
};

enum class PairingStage : uint8_t {
  None = 0,           // Idle mode.
  WaitForDevice = 1,  // User pressed on pair button. Device is discoverable and waiting for device to pair.
  PassKeyWait = 2,  // Waiting for device to enter a passkey to finish pair.
};

struct PairingState {
  PairingStage stage;
  uint32_t code;
  uint32_t startedMillis;
};

constexpr uint8_t CLOCK_SET = 0x1;
constexpr uint8_t CLOCK_ERR = 0x2;

enum TextAnimationType : uint8_t {
  None = 0,
  Static = 1,
  Scroll = 2,
};

struct NotificationState {
  StringValue text;
  TextAnimationType anim;
  size_t scrollOffset;
  size_t frameCount;
  bool persist;         // If true, doesn't cleanup text on end.
  uint32_t speed;       // Scroll speed or how long text is on screen if static.
  uint32_t prevMillis;  // Timer
};

struct ClimateState {
  float humidity;
  float temperature;
  int16_t error;
};

struct State {
  NotificationState notif;
  SlideState slide;
  bool isLedOn;
  bool repaintWatchScreen;

  uint8_t brightness;
  uint8_t clockState;
  tm time;

  ClimateState climate;
  PairingState pairing;

  /**
   * Reset notification state and cleanup resources.
   */
  void cleanNotification();

  /**
   * Add text notification to display.
   */
  void dispatchNotification(StringValue text, bool persist);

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

  void setPairingStage(PairingStage stage, uint32_t code);
  void resetPairingStage();
};
