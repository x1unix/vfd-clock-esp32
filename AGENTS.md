This is PlatformIO project for ESP32 and uses Arduino framework.

## Project summary:

Digital clock with VFD display and cheap DHT22 temperature+humidity sensor.

## Parts

### Display

VFD display is SPI based, using +5v for power but 3.3v for logic (see @docs/vfd-display).

Library for display is in @lib/vfd.

### Sensor

DHT22 temperature and humidity sensor.

Cheap and disgusting, used for prototyping. Will be replaced later with a decent part.

## Instructions

### Coding Standards

- Adhere to `.clang-format` defined in the root of the repo.
- Imports: thirdparty or stdlib is `#include <...>`, own code is `#include "..."`.
- For class members, use `m_` prefix.

### Sources

Bluetooth assigned numbers: https://bitbucket.org/bluetooth-SIG/public/src/main/assigned_numbers/
