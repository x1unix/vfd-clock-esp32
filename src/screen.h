#pragma once
#include <Arduino.h>
#include <DHT.h>
#include <DHT_U.h>
#include <array>
#include <cstdint>
#include <ctime>
#include <sys/time.h>
#include <Adafruit_Sensor.h>
#include "config.h"
#include "esp32-hal.h"
#include "state.h"
#include "main.h"
#include "vfd.h"
#include "sprites.h"
#include "text.h"
#include "ble.h"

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

  void slideshowUpdate(State &state);
  void clockUpdate(State &state);
  void clockReportError(State &state, uint8_t code);
  bool handleAnimation(NotificationState2 &state);
  void staticTextFrame(StringRef &txt);
  bool scrollTextFrame(StringRef &txt, size_t offset);
public:
  ScreenManager(vfd::Pins vfdPins);
  void setup();
  void update(State &state);
  void reset();
};
