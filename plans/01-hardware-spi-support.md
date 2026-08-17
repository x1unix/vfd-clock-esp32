# Add ESP32 hardware SPI support to the VFD driver

## Goal

Replace the VFD driver's GPIO bit-banging implementation with the ESP32 Arduino
hardware SPI peripheral. Keep a single concrete `vfd::Display` API.

The controller requires a write-only, LSB-first bus with SCK idle high, data
captured on the rising edge, active-low CS, and a maximum 500 kHz clock. Use
250 kHz, `SPI_MODE3`, and GPIO-controlled CS.

## Implementation

1. Include `<SPI.h>` in the VFD library and store an injectable `SPIClass`
   reference in `Display`, defaulting to the global `SPI` instance.
2. Initialize SCK and MOSI through `SPIClass::begin()`, with no MISO or hardware
   SS pin.
3. Keep CS under GPIO control so it remains asserted across a command and its
   variable-length payload. Wrap each frame with
   `beginTransaction()`/`endTransaction()`.
4. Replace the per-bit writer with a one-byte `SPIClass::transfer()` call while
   preserving all existing command grouping and post-command delays.
5. Keep VFD reset and enable as ordinary GPIO signals; they are not part of the
   SPI peripheral.
6. Treat the library as ESP32-only and remove the unverified AVR platform claim.
7. Document the bus settings, optional `SPIClass` injection, manual CS, and
   synchronous behavior.

## Synchronous behavior and expected benefit

Arduino-ESP32 `SPIClass::write()` and `writeBytes()` are synchronous: they load
the peripheral, start transmission, wait until the hardware reports completion,
and only then return. Stack-allocated command buffers are therefore valid for
the full transfer and may be released when the call returns.

Hardware SPI does not make display updates asynchronous. Its benefits over
manual bit-banging are precise clock generation, immunity of the serial clock
to interrupt/scheduler jitter, removal of per-bit `digitalWrite()` calls and
busy-wait delays, lower CPU instruction overhead, bulk-buffer transmission, and
standard SPI bus transactions. At the selected 250 kHz, the calling task still
waits approximately 32 microseconds per byte of wire time.

Non-blocking updates would require a separate follow-up design using ESP-IDF
queued SPI transactions, DMA, or a dedicated task. That added complexity is out
of scope unless display traffic becomes measurably disruptive.

## Verification

1. Run `pio run` for `env:espwroom32`.
2. Capture initialization and a multi-byte text write with a logic analyzer:
   SCK must idle high at approximately 250 kHz, bytes must be LSB-first, data
   must be stable on rising edges, and CS must span each full command payload.
3. Smoke-test cold power-up, reset, ASCII writes, custom glyph loading, ADRAM,
   and brightness changes on the physical display.
4. Run the clock/slideshow and check for flicker, corruption, or timer/DHT22
   interference.

## Acceptance criteria

- No per-bit GPIO loop or two-microsecond half-period delay remains.
- Existing `vfd::Display` call sites compile with hardware SPI.
- Command/data framing is unchanged.
- Measured signaling matches mode 3, LSB-first, and the 500 kHz limit.
- Both 8- and 16-position initialization remain functional.
