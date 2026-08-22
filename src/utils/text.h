#pragma once
#include <cmath>
#include <cstdint>
#include <ctime>
#include "config.h"

// Number of characters reserved for clock.
constexpr size_t WATCH_SEGMENT_WIDTH = 5;

// Number of characters reserved for side block with temp and date.
constexpr size_t SIZE_SEGMENT_WIDTH = DISPLAY_DIGITS - WATCH_SEGMENT_WIDTH;

// Position of temperature value "+12.3" in a temporary buffer.
// Has leading space before a value, therefore starts with offset 1.
constexpr size_t BUF_POS_TEMP_TEXT = 1;

// Position of temperature icon in a temporary buffer.
constexpr size_t BUF_POS_TEMP_ICON = 6;

// Position of humidity value in a temporary buffer. Takes 2 chars.
constexpr size_t BUF_POS_HUMIDITY_TEXT = BUF_POS_TEMP_ICON + 2;

// Position of humidity icon in a temporary buffer. Takes 2 chars.
constexpr size_t BUF_POS_HUMIDITY_ICON = BUF_POS_HUMIDITY_TEXT + 2;


bool renderNumber(uint32_t value, char pad, char *buffer, uint8_t width);
size_t i16ToHex(int16_t value, char *buffer);
bool formatTemp(float temperature, char *buffer);
bool formatDate(const tm &calendarTime, char *buffer);
