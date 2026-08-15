# VFD Display Library

Library for 8 and 16 chars SPI-based VFD display.

Adapted from [example Arduino sketch](../../docs/vfd-display/D214 Technical Support/Module/vfd08/vfd08.ino).

## SPI configuration

`vfd::Display` uses the ESP32 Arduino hardware SPI peripheral. It runs at
250 kHz, sends LSB first in SPI mode 3, leaves MISO unused, and controls CS as a
GPIO so it can frame variable-length commands. It uses the global `SPI` instance
by default; pass another `SPIClass` instance as the third constructor argument
when needed.

```cpp
#include "vfd.h"

vfd::Display display(16, vfd::Pins{
  .din = 23,
  .clk = 18,
  .cs = 27,
  .reset = 26,
  .enable = 25,
});
```

Transfers are synchronous. The driver does not use DMA or an asynchronous
display queue. Other devices sharing the selected SPI bus must also use Arduino
SPI transactions.
