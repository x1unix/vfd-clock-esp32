#include <Arduino.h>
#include <cstdint>
#include "button_reader.h"
#include "timer.h"

ButtonReader::ButtonReader(uint8_t pin, uint32_t interval) : m_pin(pin), m_interval(interval) {}

bool ButtonReader::setup() {
  pinMode(m_pin, INPUT);
  m_value = digitalRead(m_pin) == HIGH;
  m_candidateValue = m_value;
  m_candidateMillis = millis();
  return m_value;
}

bool ButtonReader::changed() {
  const uint32_t now = millis();
  const bool current = digitalRead(m_pin) == HIGH;

  if (current != m_candidateValue) {
    m_candidateValue = current;
    m_candidateMillis = now;
    return false;
  }

  if (current == m_value || !Timer::intervalCompare(m_interval, now, m_candidateMillis)) {
    return false;
  }

  m_value = current;
  return true;
}

bool ButtonReader::read() {
  return m_value;
}
