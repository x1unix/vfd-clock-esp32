#include <Arduino.h>
#include <cstdlib>
#include <esp32-hal-adc.h>
#include <esp32-hal.h>
#include "analog_reader.h"
#include "esp32-hal-gpio.h"
#include "timer.h"

AnalogReader8::AnalogReader8(uint8_t pin, uint8_t hysteresis, uint32_t interval) : m_pin(pin), m_hysteresis(hysteresis), m_interval(interval) {
}

uint8_t AnalogReader8::setup() {
  pinMode(m_pin, INPUT);
  m_prevValue = analogRead(m_pin) >> 4;
  m_prevMillis = millis();
  return m_prevMillis;
}

bool AnalogReader8::changed() {
  const uint32_t now = millis();
  if (!Timer::intervalCompare(m_interval, now, m_prevMillis)) {
    return false;
  }
  m_prevMillis = now;

  const uint8_t current = analogRead(m_pin) >> 4;
  const int difference = static_cast<int>(current) - static_cast<int>(m_prevValue);
  if (abs(difference) >= m_hysteresis) {
    m_prevValue = current;
    return true;
  }

  return false;
}

uint8_t AnalogReader8::read() {
  return m_prevValue;
}
