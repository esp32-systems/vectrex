# Sources

| Source | |
| --- | --- |
| [INTERNAL.TXT](http://oldies.malban.de/firstvectrex/vectrex/OTHER/TEXT/VECTREX/INTERNAL.TXT) | How the hardware works |
| [MAME](https://github.com/mamedev/mame) 0.289's `vectrex.cpp`, `vectrex_v.cpp`, `vectrex_m.cpp` | The analogue parts' delay, the clocks, when a picture ends. No code was copied |
| [vecx](https://github.com/jhawthorn/vecx) and [vectrexy](https://github.com/amaiorano/vectrexy) | The size of the screen, the FIRQ, banks. No code was copied |
| The console's own ROM, disassembled | How it uses the 6522 |
| MAME 0.289, running | Pictures and sound of some cartridges, to compare with |

## Code from the owner's other projects

| | |
| --- | --- |
| `colecovision` | The framework, the menu, settings and sound's queue, of 28th December 2026 |
| `coco-dragon`, commit 8667053 | `cpu6809` |
| `oric`, commit 3835950 | `via`, `ay8912` |

`vectrex` is new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
