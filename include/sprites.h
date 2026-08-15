#pragma once

#include <cstdint>
#include "vfd.h"

// Five-column custom character bitmap.
// CGRAM is used to store custom fonts in 8 slots (addresses 00H-07H).
// Each slot has length of 5 words. Each word is 7 bits.
//
// Actual bitmap is rotated 90 deg clockwise.
// Each word is a column, each byte is Y axis (top to bottom).
// Each element is X axis (left to right).
const vfd::Glyph cgram_sprites[] = {
  /**
   * 0x20 => 0b0100000 . # . . . . .
   * 0x46 => 0b1000110 # . . . # # .
   * 0x40 => 0b1000000 # . . . . . .
   * 0x46 => 0b1000110 # . . . # # .
   * 0x20 => 0b0100000 . # . . . . .
   */
  { 0x20, 0x46, 0x40, 0x46, 0x20 },  // Smiley

  /**
   * 0x0E => 0b0001110 . . . # # # .
   * 0x1F => 0b0011111 . . # # # # #
   * 0x3E => 0b0111110 . # # # # # .
   * 0x1F => 0b0011111 . . # # # # #
   * 0x0E => 0b0001110 . . . # # # .
   */
  { 0x0E, 0x1F, 0x3E, 0x1F, 0x0E },  // Heart

  /**
   * Degree symbol ° (top-aligned)
   * 0x06 => 0b0000110 . . . . # # .
   * 0x09 => 0b0001001 . . . # . . #
   * 0x06 => 0b0000110 . . . . # # .
   * 0x00 => 0b0000000 . . . . . . .
   * 0x00 => 0b0000000 . . . . . . .
   */
  { 0x06, 0x09, 0x06, 0x00, 0x00 },  // Degree °

  /**
   * Humidity / droplet
   * 0x38 => 0b0111000 . # # # . . .
   * 0x7C => 0b1111100 # # # # # . .
   * 0x7F => 0b1111111 # # # # # # #
   * 0x7C => 0b1111100 # # # # # . .
   * 0x38 => 0b0111000 . # # # . . .
   */
  { 0x38, 0x7C, 0x7F, 0x7C, 0x38 },  // Humidity

  /**
   * 0x41 => 0b1000001 # . . . . . #
   * 0x42 => 0b1000010 # . . . . # .
   * 0x20 => 0b0100000 . # . . . . .
   * 0x10 => 0b0010000 . . # . . . .
   * 0x08 => 0b0001000 . . . # . . .
   */
  { 0x41, 0x42, 0x20, 0x10, 0x08 },  // katakana N
  { 0x41, 0x22, 0x10, 0x08, 0x07 },  // katakana SO
  { 0x08, 0x44, 0x26, 0x15, 0x0c },  // katakana KU
  { 0x00, 0x00, 0x36, 0x36, 0x00 },  // colon
};

constexpr uint8_t CGRAM_SPRITE_COUNT =
  sizeof(cgram_sprites) / sizeof(cgram_sprites[0]);

static_assert(CGRAM_SPRITE_COUNT <= 8,
              "The VFD controller has only eight CGRAM slots");
