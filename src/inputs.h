#pragma once
#include <cstdint>
#include <DHT.h>
#include <DHT_U.h>
#include <Adafruit_Sensor.h>
#include <SensirionI2cSht4x.h>
#include "state.h"
#include "timer.h"
#include "utils/analog_reader.h"

constexpr const uint32_t TEMP_POLL_INTERVAL = 2000;
constexpr const uint32_t VOL_CHANGE_INTERVAL = 100;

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
  DHT_Unified m_dht;
  SensirionI2cSht4x m_sht40;
  AnalogReader8 m_vol;

  void pollDHT22(State &state);
  void pollSHT40(State &state);
public:
  InputsManager(uint8_t pinDht22, uint8_t pinVol);
  void setup(State &state);
  uint8_t update(State &state);
};
