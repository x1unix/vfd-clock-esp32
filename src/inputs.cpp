#include "inputs.h"
#include <cstdint>

InputsManager::InputsManager(uint8_t pinDht22, uint8_t pinVol)
  : m_dhtTimer(TEMP_POLL_INTERVAL), m_dht(pinDht22, DHT22), m_vol(pinVol, 3, VOL_CHANGE_INTERVAL) {}


void InputsManager::pollTempSensor(State &state) {
  sensors_event_t event = {};
  m_dht.temperature().getEvent(&event);
  state.temperature = event.temperature;
  m_dht.humidity().getEvent(&event);
  state.humidity = event.relative_humidity;
}

void InputsManager::setup(State &state) {
  m_dhtTimer.reset();
  m_dht.begin();
  state.brightness = m_vol.setup();
  pollTempSensor(state);
}

uint8_t InputsManager::update(State &state) {
  uint8_t changeset = 0;
  if (m_vol.changed()) {
    changeset |= InputFlag::BRIGHTNESS;
    state.brightness = m_vol.read();
  }

  if (m_dhtTimer.tick()) {
    changeset |= InputFlag::TEMPERATURE;
    pollTempSensor(state);
  }

  // TODO: add pair button
  return changeset;
}
