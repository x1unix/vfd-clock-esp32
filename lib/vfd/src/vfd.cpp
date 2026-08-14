#include "vfd.h"
#include <cstdint>

namespace vfd {
Display::Display(uint8_t charsCount, Pins pins) : m_charsCount(charsCount), m_pins(pins) {};

void Display::spiDataWrite(uint8_t data) {
  // VFD serial protocol bit order: LSB first (B0 -> B7).
  // Bytes retain their normal numeric representation (for example, 0xe4 is
  // B7..B0 = 11100100), but the rightmost bit is placed on SDI first. After
  // each clock, shifting right moves the next bit into the B0 position.
  // The manual specifies a maximum VFD clock of 0.5 MHz. Two 2 us
  // half-period delays give a conservative clock of about 250 kHz.
  for (uint8_t i = 0; i < 8; ++i) {
    digitalWrite(m_pins.clk, LOW);
    digitalWrite(m_pins.din, (data & 0x01) ? HIGH : LOW);
    data >>= 1;
    delayMicroseconds(2);  // TODO: use non-blocking

    digitalWrite(m_pins.clk, HIGH);
    delayMicroseconds(2);
  }
};

void Display::sendCommand(Command cmd) {
  // TODO: is setting CLK necessary here if spiDataWrite does that?
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandByte(cmd));
  digitalWrite(m_pins.cs, HIGH);
  delayMicroseconds(2);
};

void Display::show() {
  sendCommand(Command::DisplayNormal);
};

void Display::setup() {
  // Prepare pins
  pinMode(m_pins.din, OUTPUT);
  pinMode(m_pins.clk, OUTPUT);
  pinMode(m_pins.cs, OUTPUT);
  pinMode(m_pins.enable, OUTPUT);
  pinMode(m_pins.reset, OUTPUT);

  // Establish inactive bus states before enabling the display.
  digitalWrite(m_pins.din, LOW);
  digitalWrite(m_pins.clk, HIGH);
  digitalWrite(m_pins.cs, HIGH);
  digitalWrite(m_pins.reset, HIGH);

  digitalWrite(m_pins.enable, HIGH);
  delay(100);

  // Active-low reset pulse.
  digitalWrite(m_pins.reset, LOW);
  delayMicroseconds(5);
  digitalWrite(m_pins.reset, HIGH);
  delayMicroseconds(5);

  // Set the number of display positions. The controller expects count - 1:
  // 6 positions = 0x05, 8 = 0x07, 12 = 0x0b, 16 = 0x0f.
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandByte(Command::SetDisplayTiming));
  spiDataWrite(m_charsCount - 1);
  digitalWrite(m_pins.cs, HIGH);
  delayMicroseconds(5);

  // Set brightness to maximum (valid range: 0x01 to 0xff).
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandByte(Command::SetBrightness));
  spiDataWrite(VFD_BRIGHTNESS_MAX);
  digitalWrite(m_pins.cs, HIGH);
  delayMicroseconds(5);
};

void Display::write(uint8_t position, uint8_t charCode) {
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandWithAddress(Command::WriteDcram, position));
  spiDataWrite(charCode);
  digitalWrite(m_pins.cs, HIGH);
};

void Display::write(uint8_t position, const char* text) {
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandWithAddress(Command::WriteDcram, position));
  while (*text != '\0') {
    spiDataWrite(static_cast<uint8_t>(*text));
    text++;
  }
  digitalWrite(m_pins.cs, HIGH);
  show();
};

bool Display::loadGlyph(uint8_t slot, const Glyph& glyph) {
  if (slot > GLYPH_MAX) {
    // The VFD controller has only 8 CGRAM slots
    return false;
  }

  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandWithAddress(Command::WriteCgram, slot));
  for (uint8_t i = 0; i < GLYPH_SIZE; i++) {
    spiDataWrite(glyph[i]);
  }
  digitalWrite(m_pins.cs, HIGH);
  return true;
};

void Display::writeADRAM(uint8_t position, uint8_t symbol) {
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandWithAddress(Command::WriteAdram, position));
  spiDataWrite(symbol & 0x03);
  digitalWrite(m_pins.cs, HIGH);
  show();
};

void Display::setBrightness(uint8_t brightness) {
  digitalWrite(m_pins.cs, LOW);
  spiDataWrite(commandByte(Command::SetBrightness));
  spiDataWrite(brightness);
  digitalWrite(m_pins.cs, HIGH);
  delayMicroseconds(5);
};

}
