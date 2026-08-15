#include "vfd.h"
#include <cstring>

namespace vfd {

Display::Display(uint8_t charsCount, Pins pins, SPIClass& spi)
  : m_charsCount(charsCount),
    m_pins(pins),
    m_spi(spi),
    m_spiSettings(SPI_CLOCK_FREQUENCY, LSBFIRST, SPI_MODE3) {}

void Display::beginTransfer() {
  m_spi.beginTransaction(m_spiSettings);
  digitalWrite(m_pins.cs, LOW);
}

void Display::endTransfer() {
  digitalWrite(m_pins.cs, HIGH);
  m_spi.endTransaction();
}

void Display::writeFrame(const uint8_t* data, size_t size) {
  beginTransfer();
  m_spi.writeBytes(data, size);
  endTransfer();
}

void Display::sendCommand(Command cmd) {
  const uint8_t data[] = { commandByte(cmd) };
  writeFrame(data, sizeof(data));
  delayMicroseconds(5);
}

void Display::show() {
  sendCommand(Command::DisplayNormal);
}

void Display::setup() {
  pinMode(m_pins.cs, OUTPUT);
  digitalWrite(m_pins.cs, HIGH);

  // CS remains under GPIO control so one frame can contain a command and a
  // variable number of data bytes.
  m_spi.begin(m_pins.clk, -1, m_pins.din, -1);

  // Apply mode 3 before the display is enabled so SCK is already idle-high
  // during the power stabilization delay.
  m_spi.beginTransaction(m_spiSettings);
  m_spi.endTransaction();

  pinMode(m_pins.enable, OUTPUT);
  pinMode(m_pins.reset, OUTPUT);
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
  const uint8_t timing[] = {
    commandByte(Command::SetDisplayTiming),
    static_cast<uint8_t>(m_charsCount - 1),
  };
  writeFrame(timing, sizeof(timing));
  delayMicroseconds(5);

  // Set brightness to maximum (valid range: 0x01 to 0xff).
  const uint8_t brightness[] = {
    commandByte(Command::SetBrightness),
    VFD_BRIGHTNESS_MAX,
  };
  writeFrame(brightness, sizeof(brightness));
  delayMicroseconds(5);
}

void Display::write(uint8_t position, uint8_t charCode) {
  const uint8_t data[] = {
    commandWithAddress(Command::WriteDcram, position),
    charCode,
  };
  writeFrame(data, sizeof(data));
  show();
}

void Display::write(uint8_t position, const char* text) {
  write(position, text, std::strlen(text));
}

void Display::write(uint8_t position, const char* text, size_t length) {
  beginTransfer();
  m_spi.write(commandWithAddress(Command::WriteDcram, position));
  m_spi.writeBytes(reinterpret_cast<const uint8_t*>(text), length);
  endTransfer();
  show();
}

bool Display::loadGlyph(uint8_t slot, const Glyph& glyph) {
  if (slot > GLYPH_MAX) {
    // The VFD controller has only 8 CGRAM slots.
    return false;
  }

  uint8_t data[GLYPH_SIZE + 1] = {
    commandWithAddress(Command::WriteCgram, slot),
  };
  for (uint8_t i = 0; i < GLYPH_SIZE; i++) {
    data[i + 1] = glyph[i];
  }
  writeFrame(data, sizeof(data));
  return true;
}

void Display::writeADRAM(uint8_t position, uint8_t symbol) {
  const uint8_t data[] = {
    commandWithAddress(Command::WriteAdram, position),
    static_cast<uint8_t>(symbol & 0x03),
  };
  writeFrame(data, sizeof(data));
  show();
}

void Display::setBrightness(uint8_t brightness) {
  const uint8_t data[] = {
    commandByte(Command::SetBrightness),
    brightness,
  };
  writeFrame(data, sizeof(data));
  delayMicroseconds(5);
}

}
