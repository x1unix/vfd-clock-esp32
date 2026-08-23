# Parts

List of parts used in the project:

## Board

ESP32-WROOM32

Stack: Arduino framework, ESP-IDF, PlatformIO

## Display

Futaba 8-md-06inkm 16-character VFD display. Uses SPI protocol for communication.
Logic uses 3.3v, but display VCC is 5v.

Library: ../lib/vfd/
Docs: ./vfd-display/

### Power Consumption

Depends on current brightness:

- Min: 110mA
- Max: 155mA

## Environment Sensor

Sensirion SHT40 used for temperature and humidity.

Library installed via PlatformIO.

## Other

- 10kO Potentiometer: screen brightness control.
- Button + 10kO pull-up resistor: Bluetooth pairing mode toggle button.
