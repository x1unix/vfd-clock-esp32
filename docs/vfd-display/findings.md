# VFD Display Findings

## Purchased hardware

The purchased display is the seller's **8-position (often described as "8-bit") serial variant**. It has a UART controller board installed above the VFD module.

The exposed pins are labeled:

- `GD`
- `VC`
- `RX`
- `TX`
- `GD`
- `232 RX`
- `232 TX`

The controller board is marked **`LGL 9600.N.8.1`** and contains a **3PEAK 3232E RS-232 transceiver**.

The board marking establishes the serial framing as:

- 9600 baud
- No parity
- 8 data bits
- 1 stop bit

In conventional notation, this is **9600 8N1**.

## Supplied documentation

No UART-specific manual, command protocol, or UART example was found in this directory. In particular, the supplied material does not specify:

- The commands accepted by the UART controller board
- Whether ordinary text can be sent directly as ASCII
- Line termination requirements such as CR, LF, or CRLF
- Cursor, brightness, clear-screen, or custom-character commands for the UART board
- Flow control
- The supply voltage expected on `VC`
- Whether the logic-level `RX` and `TX` pins use 3.3 V or 5 V signaling

The two `Module` directories contain duplicate copies of the same 8-position documentation and examples.

### Arduino and C51 examples

The supplied Arduino sketch and C51 example operate the **bare VFD module**, not the installed UART controller board. They use a synchronous, SPI-like interface consisting of:

- `DIN`/`DA` — serial data
- `CLK`/`CP` — serial clock
- `CS` — chip select
- `RESET`
- An optional power-enable signal

The implementation sends bytes least-significant bit first. The Arduino example identifies a maximum VFD serial clock of 0.5 MHz.

Relevant files:

- `D214 Technical Support/Module Programs and Reference Manuals/vfd08/vfd08.ino`
- `D214 Technical Support/Module Programs and Reference Manuals/c51 demo.c`
- Duplicate copies under `D214 Technical Support/Module/`

The example under `D214 Technical Support/16-bit Module/` also drives the bare display using the same type of synchronous interface; it is not a UART example.

### VFD manual and schematic

`8-bit VFD Display Manual.pdf` is the specification for the underlying **Futaba 8-MD-06INKM** VFD. In this manual, "serial transfer" means the clocked `CS`/`CP`/`DA` interface. It does **not** mean asynchronous UART.

The manual and examples indicate that the seller's "8-bit" description refers to an **8-digit/8-position display**, rather than an 8-bit versus 16-bit UART data format. Both display variants receive 8-bit command bytes.

`Hardware Schematic.JPG` likewise documents the bare VFD and its synchronous interface, not the added UART board.

`G51 Circuit Diagram.pdf` is an unrelated mains power-supply schematic and contains no UART protocol information.

## Probable connector interpretation

Based on the labels and the presence of the 3232E transceiver, the connector most likely exposes the same UART through two different electrical interfaces:

| Pins | Probable purpose |
|---|---|
| `VC`, `GD` | Controller-board power and ground |
| `RX`, `TX`, `GD` | Logic-level UART |
| `232 RX`, `232 TX`, `GD` | RS-232-level UART through the 3232E |

`GD` is probably an abbreviation or mistranslation of `GND`, and `VC` probably means `VCC`. These meanings and their voltage ratings are not confirmed by the supplied documents.

For a logic-level UART connection, the usual crossed wiring would be host/adapter `TX` to display-board `RX`, host/adapter `RX` to display-board `TX`, and ground to `GD`.

## Electrical cautions

- Do not connect MCU GPIO or a USB-to-TTL UART adapter to `232 RX` or `232 TX`. RS-232 signaling is electrically incompatible with TTL/CMOS UART signaling.
- Use either the logic-level UART pins or the RS-232 pins, not both simultaneously.
- Confirm the required `VC` supply voltage before powering the board.
- Measure or otherwise confirm the ordinary `RX`/`TX` logic voltage before connecting a 3.3 V-only device.
- Pin labels are normally from the display board's perspective, but this should be confirmed before driving a signal.

## Remaining work

The UART command protocol still needs to be obtained from the seller or determined experimentally. A conservative initial test would use the logic-level interface at 9600 8N1, first observing `TX` for any startup output and then trying short printable ASCII strings with no terminator, CR, LF, and CRLF. Voltage levels should be established before performing that test.
