#include "inputs.h"
#include "state.h"
#include <cstdint>
#include <SensirionI2cSht4x.h>
#include <Wire.h>

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

InputsManager::InputsManager(uint8_t pinVol, uint8_t pinBtnPair)
  : m_climateTimer(TEMP_POLL_INTERVAL), m_sht40(), m_vol(pinVol, 3, VOL_CHANGE_INTERVAL),
    m_pairBtn(pinBtnPair, BTN_PAIR_DEBOUNCE_INTERVAL) {}


void InputsManager::setup(State &state) {
  state.brightness = m_vol.setup();
  m_climateTimer.reset();
  m_pairBtn.setup();
  Wire.begin();
  m_sht40.begin(Wire, SHT40_I2C_ADDR_44);
  state.climate.error = m_sht40.softReset();
  if (state.climate.error == NO_ERROR) {
    pollSHT40(state);
  }
}

void InputsManager::pollSHT40(State &state) {
  float temp = 0.0;
  float humid = 0.0;
  state.climate.error = m_sht40.measureMediumPrecision(temp, humid);
  if (state.climate.error == NO_ERROR) {
    state.climate.humidity = humid;
    state.climate.temperature = temp;
  }
}

uint8_t InputsManager::update(State &state) {
  uint8_t changeset = 0;
  if (m_vol.changed()) {
    changeset |= InputFlag::BRIGHTNESS;
    state.brightness = m_vol.read();
  }

  if (m_climateTimer.tick()) {
    changeset |= InputFlag::TEMPERATURE;
    pollSHT40(state);
  }

  // NOTE: button wired with external pullup resistor.
  if (m_pairBtn.changed() && !m_pairBtn.read()) {
    // TODO: use push+pull with interrupt
    changeset |= InputFlag::PAIR_BUTTON;
    if (state.pairing.stage != PairingStage::None) {
      // Undo stage.
      state.resetPairingStage();
    } else {
      state.setPairingStage(PairingStage::WaitForDevice, 0);
    }
  }

  return changeset;
}
