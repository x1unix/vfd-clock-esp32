#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <cstdint>

namespace vfd {
// Commands documented for the Futaba CIG-VFD controller. The RAM-write
// commands are base values; OR the desired RAM address into the low bits.
enum class Command : uint8_t {
  WriteDcram = 0x20,        // Low 5 bits: display position (0x00-0x17).
  WriteCgram = 0x40,        // Low 3 bits: custom-character slot (0x00-0x07).
  WriteAdram = 0x60,        // Low 5 bits: additional-output position.
  WriteUram = 0x80,         // Low 3 bits: universal-data RAM address.
  SetDisplayTiming = 0xe0,  // Next byte selects the number of grids/digits.
  SetBrightness = 0xe4,     // Next byte is the dimming value.
  DisplayNormal = 0xe8,
  DisplayAllOn = 0xe9,  // Segment test; manual says not for normal use.
  DisplayAllOff = 0xea,
  StandbyOff = 0xec,
  StandbyOn = 0xed,
};

constexpr uint8_t commandByte(Command command) {
  return static_cast<uint8_t>(command);
}

constexpr uint8_t commandWithAddress(Command command, uint8_t address) {
  return commandByte(command) | address;
}

constexpr uint8_t VFD_BRIGHTNESS_MAX = 0xff;
constexpr uint8_t CGROM_ASCII_ZERO = '0';

constexpr size_t GLYPH_SIZE = 5;
constexpr size_t GLYPH_MAX = 7;

// Five-column custom character bitmap.
// CGRAM is used to store custom fonts in 8 slots (addresses 00H-07H).
// Each slot has length of 5 words. Each word is 7 bits.
//
// Actual bitmap is rotated 90 deg clockwise.
// Each word is a column, each byte is Y axis (top to bottom).
// Each element is X axis (left to right).
using Glyph = uint8_t[GLYPH_SIZE];

struct Pins {
  uint8_t din;
  uint8_t clk;
  uint8_t cs;
  uint8_t reset;
  uint8_t enable;
};

class Display {
private:
  static constexpr uint32_t SPI_CLOCK_FREQUENCY = 250000;

  uint8_t m_charsCount;
  Pins m_pins;
  SPIClass& m_spi;
  SPISettings m_spiSettings;

  void beginTransfer();
  void endTransfer();
  void writeFrame(const uint8_t* data, size_t size);

public:
  /**
   * Create a new instance of display library.
   *
   * Accepts a number of display characters (usually 8 or 16) and pins to use.
   */
  Display(uint8_t charsCount, Pins pins, SPIClass& spi = SPI);

  /**
   * Sends display command via SPI.
   */
  void sendCommand(Command cmd);

  /**
   * Repaint text
   */
  void show();

  /**
   * Configure and initialize display.
   */
  void setup();

  /**
   * Display character at given position.
   *
   * Character can be an ASCII character or a font sprite number.
   */
  void write(uint8_t position, uint8_t charCode);

  /**
   * Write string at given position.
   */
  void write(uint8_t position, const char* text);

  /**
   * Write exactly length characters at given position.
   *
   * The buffer does not need to be null-terminated.
   */
  void write(uint8_t position, const char* text, size_t length);

  /**
   * Save custom font glyph (sprite) into CGRAM.
   *
   * CGRAM provides 8 addresses: 00H-07H to load and store glyphs.
   */
  bool loadGlyph(uint8_t slot, const Glyph& glyph);

  /**
   * Set display brightness.
   */
  void setBrightness(uint8_t brightness);

  void writeADRAM(uint8_t position, uint8_t symbol);
};

}
