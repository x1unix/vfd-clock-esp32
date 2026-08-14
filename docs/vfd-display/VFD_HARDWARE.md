# VFD hardware and interfaces

## Display variants

The supplied manuals describe these bare Futaba character VFDs:

| Seller name | Futaba model | Visible cells | Character matrix |
|---|---|---:|---:|
| "8-bit" | 8-MD-06INKM | 8 | 5x7 |
| "16-bit" | 16-SD-13GINK | 16 | 5x7 |

"Bit" is seller terminology for a display position. It is not the serial word
width or microcontroller width.

## Bare-module synchronous interface

The Arduino and C51 examples drive the bare VFD controller through a
synchronous, write-only, SPI-like interface:

| Pin | Meaning |
|---|---|
| `VCC` | Module power input; use the supply required by the particular module |
| `GND` | Power and signal ground |
| `SDI`, `DA`, or `DIN` | Serial data input |
| `CLK`, `CK`, or `CP` | Serial clock |
| `CS` | Active-low chip select / transfer framing |
| `RESET` or `RS` | Optional active-low controller reset |
| `EN` | Optional active-high module/power enable |

Some modules expose only `VCC`, `GND`, `CS`, `CLK`, and `SDI`. This is valid:
the vendor example comments state that modules without `RESET` use an internal
RC reset and modules without `EN` connect enable internally. Keep an initial
power-stabilization delay before sending initialization commands.

## ESP32 connection used by `vfd-esp32.ino`

The working test connection for a conventional ESP32 DevKit/WROOM is:

| ESP32 | Bare VFD |
|---|---|
| GPIO 23 | `SDI` / `DA` |
| GPIO 18 | `CLK` / `CP` |
| GPIO 27 | `CS` |
| GND | `GND` |
| Appropriate external supply | `VCC` |

The sketch also defines GPIO 26 for `RESET` and GPIO 25 for `EN`. Leave them
unconnected when those pins do not exist on the VFD. Driving unconnected ESP32
outputs has no effect on the module.

The supplied schematic labels the controller logic rail as 3.3 V. Direct ESP32
logic-level wiring has also been tested successfully without a level shifter.
This observation does not establish the module's `VCC` supply requirement. Do
not power the VFD from an ESP32 GPIO, and do not assume the ESP32 `3V3` regulator
can supply the module. Always share ground between the supplies.

The external heartbeat LED in the ESP32 example uses GPIO 32. Connect the GPIO
through a current-limiting resistor to the LED anode and connect its cathode to
ground.

## Added UART controller board

One seller assembly has a separate controller board fitted above the bare VFD.
Its connector exposes:

- `VC`, `GD`
- logic-level `RX`, `TX`
- `232 RX`, `232 TX`

The board is marked `LGL 9600.N.8.1` and contains a 3PEAK 3232E RS-232
transceiver. The marking indicates 9600 baud, no parity, eight data bits, and
one stop bit (9600 8N1).

This UART interface is not the interface implemented by the supplied Arduino
or C51 examples. Those examples require access to `CS`, `CLK`, and `SDI` on the
bare VFD. No UART command protocol is present in the supplied files.

Do not connect ESP32/Arduino GPIO to `232 RX` or `232 TX`; those are RS-232
voltage-level pins. The ordinary `RX`/`TX` pins are the probable logic-level
interface, but their voltage and the required `VC` supply are not specified in
the supplied documentation.

