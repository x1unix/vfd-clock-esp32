# Character ROM and custom fonts

The display controller turns each DCRAM character code into a 5x7 pixel pattern.
Codes can refer either to the fixed character-generator ROM (CGROM) or to one of
eight user-defined character-generator RAM (CGRAM) slots.

## Built-in character ROM differs by model

The two supplied displays do not contain the same extended character ROM.

| Display | Manual table | Encoding represented by the glyph table |
|---|---|---|
| 8-MD-06INKM | General-purpose code 02 | IBM CP437-style layout |
| 16-SD-13GINK | General-purpose code 07 | IBM CP866 Cyrillic layout |

The tables appear on PDF page 15 (printed page 4-13) of the respective manuals:

- [8-MD-06INKM character table](<D214 Technical Support/Module Programs and Reference Manuals/8-bit VFD Display Manual.pdf>)
- [16-SD-13GINK character table](<D214 Technical Support/16-bit Module/Reference 016SD013GINK_A_03.pdf>)

Both models contain ordinary ASCII in `0x20` through `0x7E`. Codes above
`0x7F` are model-dependent. No command in either manual selects or changes the
code page; it is fixed by the installed CGROM.

The 8-position code-02 ROM provides accented Western European letters,
currency signs, Greek and mathematical symbols, arrows, shading, blocks, and
box-drawing characters. It does not provide a complete Cyrillic alphabet.

The 16-position code-07 ROM matches CP866. Its principal Cyrillic ranges are:

| Codes | Characters |
|---:|---|
| `0x80`-`0x9F` | Uppercase Russian `А`-`Я` |
| `0xA0`-`0xAF` | Lowercase `а`-`п` |
| `0xE0`-`0xEF` | Lowercase `р`-`я` |
| `0xF0`, `0xF1` | `Ё`, `ё` |
| `0xF2`-`0xF7` | `Є`, `є`, `Ї`, `ї`, `Ў`, `ў` |

The other CP866 extended ranges contain shading, blocks, box drawing, and
symbols such as degree and numero (`№`).

The display does not decode UTF-8. Cyrillic text must be converted to the raw
single-byte CP866 codes before it is sent to the 16-position model. For example,
`ПРИВЕТ` is:

```cpp
const uint8_t privet[] = {
  0x8F, 0x90, 0x88, 0x82, 0x85, 0x92
};

for (uint8_t i = 0; i < sizeof(privet); ++i) {
  VFD_WriteCharCode(i, privet[i]);
}
```

Those same byte values select unrelated CP437 glyphs on the 8-position model.

## CGRAM capacity

Each custom glyph is a 5x7 matrix:

```text
5 columns x 7 rows = 35 meaningful bits
```

CGRAM has a three-bit slot address, so it holds eight glyphs (`0x00` through
`0x07`). The number of visible cells does not change this capacity:

- The 16-position display has 16 DCRAM cells.
- It still has only eight CGRAM glyph slots.
- One custom glyph may be referenced by any number of visible cells.
- At most eight different custom glyph definitions can be resident at once.

Changing a CGRAM slot changes the glyph used by every DCRAM cell containing
that slot's character code.

## Packing 35 pixels into five bytes

The protocol transfers a custom glyph as five bytes. Bits 0 through 6 of each
byte are pixels; bit 7 is ignored. For the 16-SD-13GINK anode mapping:

```text
             byte 0  byte 1  byte 2  byte 3  byte 4
bit 0:         D0      D1      D2      D3      D4
bit 1:         D5      D6      D7      D8      D9
bit 2:        D10     D11     D12     D13     D14
bit 3:        D15     D16     D17     D18     D19
bit 4:        D20     D21     D22     D23     D24
bit 5:        D25     D26     D27     D28     D29
bit 6:        D30     D31     D32     D33     D34
bit 7:       unused  unused  unused  unused  unused
```

Thus a C bitmap is one byte per column:

```cpp
const uint8_t glyph[5] = {
  column0, column1, column2, column3, column4
};
```

The meaningful storage is 35 bits, while the wire representation occupies 40
bits because each transmitted byte has an unused high bit.

## Defining and displaying a custom glyph

Defining slot `n` requires a CGRAM write command followed by five bitmap bytes:

```text
CS low
0x40 | n
glyph[0]
glyph[1]
glyph[2]
glyph[3]
glyph[4]
CS high
```

Displaying it is a separate DCRAM operation. Write the slot number as the
character code for the desired display position:

```text
CS low
0x20 | display_position
n                              character code 0x00-0x07
CS high
0xE8                           normal display operation
```

The ESP32 example splits these operations:

- `VFD_LoadSprite(slot, bitmap)` writes one definition into CGRAM.
- `VFD_DrawSprite(position, slot)` writes an already-loaded slot number into
  the selected DCRAM position.

`setup()` loads the `cgram_sprites` array once after initialization. `loop()`
only draws the resident sprites, avoiding unnecessary CGRAM writes.

The katakana shapes in the vendor and ESP32 demos come from custom bitmap data.
They are not evidence of a built-in katakana code page.

## Related spreadsheet

`Simple Character Bitmap Extraction Table.xlsx` is a helper for constructing
custom bitmap values. It does not document another built-in character set.
