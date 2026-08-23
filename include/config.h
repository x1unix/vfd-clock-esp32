#pragma once
#include <cstdint>

constexpr uint8_t PIN_VOL_BRIGHTNESS = 34;
constexpr uint8_t PIN_BTN_PAIR = 35;
constexpr uint32_t BLE_PAIRING_TIMEOUT_INTERVAL = 120000;

// Set this to match the connected display. Supported values: 6, 8, 12, 16.
constexpr uint8_t DISPLAY_DIGITS = 16;

// VFD display pins
constexpr uint8_t VFD_DIN_PIN = 23;
constexpr uint8_t VFD_CLK_PIN = 18;
constexpr uint8_t VFD_CS_PIN = 27;
constexpr uint8_t VFD_RESET_PIN = 26;
constexpr uint8_t VFD_EN_PIN = 25;

constexpr uint32_t CPU_FREQ_MAX = 240;
constexpr uint32_t CPU_FREQ_MODERATE = 80;
