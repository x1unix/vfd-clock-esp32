#pragma once
#include <cmath>
#include <cstdint>
bool renderNumber(uint32_t value, char pad, char *buffer, uint8_t width);
bool formatTemp(float temperature, char *buffer);
