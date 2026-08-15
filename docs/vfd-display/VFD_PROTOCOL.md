# Futaba CIG-VFD controller protocol

This note summarizes the common command set documented by the 8-MD-06INKM and
16-SD-13GINK manuals and exercised by the vendor Arduino/C51 examples.

## Serial transfer

- Transfers are framed by active-low `CS`.
- Bytes are transmitted least-significant bit first.
- The vendor bit-bang code drives `CLK` low, sets `SDI`, and then drives `CLK`
  high for each bit.
- The manual specifies a maximum serial clock of 0.5 MHz.
- The project library uses ESP32 hardware SPI configured for 250 kHz, LSB
  first, and SPI mode 3. CS remains software-controlled so it stays low across
  a command and all following data bytes.
- There is no read operation in the supplied examples.

This is a synchronous serial bus, despite the manual sometimes calling it
"serial transfer." It is not asynchronous UART.

## Documented command families

| First byte | Command | Following data |
|---:|---|---|
| `0x20 | address` | DCRAM data write | One or more character codes |
| `0x40 | slot` | CGRAM data write | Five bytes per custom 5x7 glyph |
| `0x60 | address` | ADRAM data write | Low four bits control additional outputs |
| `0x80 | address` | URAM data write | Two bytes of grid-output data |
| `0xE0` | Display timing / digit count | One timing byte |
| `0xE4` | Dimming set | One brightness byte |
| `0xE8` | Normal display operation | None |
| `0xE9` | All display lights on | None; test mode, not recommended for normal use |
| `0xEA` | All display lights off | None |
| `0xEC` | Normal power mode | None |
| `0xED` | Standby mode | None |

The manuals define command bits rather than all expanded byte values. `0xE8`,
`0xE9`, and `0xEA` are the useful combinations of the display-light command's
`LS` and `HS` bits. The all-on combinations are marked "Don't use it" in the
normal-operation table, although the vendor demo uses `0xE9` as a segment test.

The project library names these values in the `vfd::Command` enum.

## DCRAM: characters displayed in cells

DCRAM stores character codes, not pixel data. Send a DCRAM command containing
the starting address followed by character codes:

```text
CS low
0x20 | starting_position
character_code_0
character_code_1
...
CS high
0xE8                         normal display operation
```

The controller automatically increments the DCRAM address during a continuous
write. The common controller documents addresses `0x00` through `0x17` (24
addresses); the configured display timing determines how many physical grids
are active. The 8- and 16-position products use the first 8 or 16 positions.

Writing a shorter string updates only those addressed cells. It does not clear
the remaining cells. To clear visible content, write a space (`0x20`) to every
configured position, or temporarily use the all-off display command.

## Display timing and position count

Initialization sends `0xE0`, followed by a timing byte. With universal timing
disabled, the low nibble selects the number of grids as `count - 1`:

| Visible positions | Timing byte |
|---:|---:|
| 6 | `0x05` |
| 8 | `0x07` |
| 12 | `0x0B` |
| 16 | `0x0F` |

The timing command must be issued before enabling normal display operation.
The ESP32 example derives the byte from `DISPLAY_DIGITS - 1`.

## Brightness

Send `0xE4` followed by an eight-bit dimming value. The manual describes 240
effective levels:

- `0x00` is the reset/initial value and minimum output.
- Values `0x01` through `0xEF` increase brightness.
- Values `0xF0` through `0xFF` share the maximum 240/255 level.

The example sends `0xFF` for maximum brightness.

## ADRAM and URAM

ADRAM controls up to four additional anode outputs per display timing position.
Their physical meanings are product-specific symbols or annunciators. The
16-SD-13GINK connection table maps `AD1` to its `B1` output. The current ESP32
helper masks ADRAM data with `0x03`, exposing two bits, while the generic manual
format permits four (`0x0F`).

URAM controls grid outputs during universal timing. The individual 8- and
16-position specifications disable universal timing for normal operation, so
the supplied examples do not use URAM.

## Typical initialization

For a module without exposed `EN` or `RESET`:

1. Set `CS` high and `CLK` to its idle state.
2. Apply the correct module supply and wait at least 100 ms.
3. Send `0xE0`, then `DISPLAY_DIGITS - 1`.
4. Send `0xE4`, then the desired brightness.
5. Write character data into DCRAM.
6. Send `0xE8` for normal display operation.

Modules with `RESET` may receive an active-low reset pulse after the supply
delay. Modules with `EN` may have enable asserted before that delay.
