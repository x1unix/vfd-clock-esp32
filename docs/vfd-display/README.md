# Futaba VFD documentation notes

This directory contains vendor documentation, reference firmware, schematics,
and working Arduino/ESP32 examples for Futaba 5x7 character VFD modules.

The seller calls the products "8-bit" and "16-bit." In the supplied material,
those names mean **8-position** and **16-position** displays. Both controllers
exchange ordinary 8-bit command and data bytes.

## Notes in this directory

- [Hardware and interfaces](VFD_HARDWARE.md) — bare-module wiring, ESP32
  connections, and the separate UART controller board.
- [Controller protocol](VFD_PROTOCOL.md) — synchronous transfer, commands,
  memory types, initialization, brightness, and display modes.
- [Character sets and custom fonts](VFD_CHARACTERS.md) — model-specific CGROM
  tables, CP437/CP866 mappings, CGRAM layout, and custom-character examples.
- [Initial investigation](findings.md) — investigation of the seller's UART
  controller board and unresolved UART protocol questions.
- [ESP32 test sketch](vfd-esp32.ino) — working software-SPI example.

## Primary supplied sources

- [8-MD-06INKM manual](<D214 Technical Support/Module Programs and Reference Manuals/8-bit VFD Display Manual.pdf>)
- [16-SD-13GINK manual](<D214 Technical Support/16-bit Module/Reference 016SD013GINK_A_03.pdf>)
- [Vendor Arduino example](<D214 Technical Support/Module Programs and Reference Manuals/vfd08/vfd08.ino>)
- [Vendor 8-position C51 example](<D214 Technical Support/Module Programs and Reference Manuals/c51 demo.c>)
- [Vendor 16-position C51 example](<D214 Technical Support/16-bit Module/1.c>)
- [Bare-module schematic](<D214 Technical Support/Module Programs and Reference Manuals/Hardware Schematic.JPG>)

The two `Module` directories contain some duplicate source and documentation.
`G51 Circuit Diagram.pdf` is an unrelated mains power-supply schematic.

