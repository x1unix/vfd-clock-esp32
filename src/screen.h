#pragma once
#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <cstdint>
#include <ctime>
#include <string_view>
#include <sys/time.h>
#include <Adafruit_Sensor.h>
#include "config.h"
#include "state.h"
#include "utils/text.h"
#include "vfd.h"
#include "timer.h"

/**
 * Manages VFD screen device based on application state.
 */
class ScreenManager {
private:
  // DHT_Unified m_dht;
  vfd::Display m_vfd;
  Timer m_clockTimer;
  Timer m_sidebarTimer;
  char m_notifBuf[DISPLAY_DIGITS];
  std::array<char, SIZE_SEGMENT_WIDTH> m_statusBuf;

  void slideshowUpdate(State &state);
  void clockUpdate(State &state);
  void clockReportError(State &state, uint8_t code);
  bool handleAnimation(NotificationState &state);
  void staticTextFrame(std::string_view text);
  bool scrollTextFrame(std::string_view text, size_t offset);
public:
  ScreenManager(vfd::Pins vfdPins);
  void setup(State &state);
  void update(State &state);
  void setBrightness(uint8_t val);
  void reset();
};
