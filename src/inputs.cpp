#include "inputs.h"
#include "SensirionErrors.h"
#include <cstdint>
#include <SensirionI2cSht4x.h>
#include <Wire.h>

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

InputsManager::InputsManager(uint8_t pinDht22, uint8_t pinVol)
  : m_climateTimer(TEMP_POLL_INTERVAL), m_dht(pinDht22, DHT22), m_sht40(),
    m_vol(pinVol, 3, VOL_CHANGE_INTERVAL) {}


void InputsManager::pollDHT22(State &state) {
  sensors_event_t event = {};
  m_dht.temperature().getEvent(&event);
  state.climate.temperature = event.temperature;
  m_dht.humidity().getEvent(&event);
  state.climate.humidity = event.relative_humidity;
}

void InputsManager::setup(State &state) {
  state.brightness = m_vol.setup();
  m_climateTimer.reset();
  // m_dht.begin();
  // pollDHT22(state);
  Wire.begin();
  m_sht40.begin(Wire, SHT40_I2C_ADDR_44);
  state.climate.error = m_sht40.softReset();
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
    // pollDHT22(state);
    pollSHT40(state);
  }

  // TODO: add pair button
  return changeset;
}
