#pragma once
#include <cstdint>
#include <SensirionI2cSht4x.h>
#include "state.h"
#include "timer.h"
#include "utils/analog_reader.h"
#include "utils/button_reader.h"

constexpr const uint32_t TEMP_POLL_INTERVAL = 2000;
constexpr const uint32_t VOL_CHANGE_INTERVAL = 100;
constexpr const uint32_t BTN_PAIR_DEBOUNCE_INTERVAL = 500;

/**
 * Input changes flag values.
 */
namespace InputFlag {
static constexpr uint8_t BRIGHTNESS = 1 << 0;
static constexpr uint8_t PAIR_BUTTON = 1 << 1;
static constexpr uint8_t TEMPERATURE = 1 << 2;
}

/**
 * Class to manage input devices (sensors, buttons, etc).
 */
class InputsManager {
private:
  Timer m_climateTimer;
  SensirionI2cSht4x m_sht40;
  AnalogReader8 m_vol;
  ButtonReader m_pairBtn;

  void pollDHT22(State &state);
  void pollSHT40(State &state);
public:
  InputsManager(uint8_t pinVol, uint8_t pinBtnPair);
  void setup(State &state);
  uint8_t update(State &state);
};
