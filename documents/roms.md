# The ROM, and games

**It needs the console's own ROM**, 8K, which has Mine Storm in it too. It isn't here, and has to come from somewhere else. MAME's `vectrex.zip` has both of these.

| | The American | The international, which can be left out |
| --- | --- | --- |
| Name | `exec_rom.bin` | `exec_rom_intl_284001-1.bin` |
| CRC-32 | `BA13FB57` | `6D2BD167` |
| SHA-256 | `320ccdcc1b5632ebde310b6416c26f49e2faa02c6b485a5e142a22dc616d0d14` | `b3fbff942ea6e5ccf23c64fd20600d9517dd89d65e7edd9f676fe58804d79263` |

On the board's SD card they go in `/systems/roms/vectrex`. On a PC it is the same on its storage, or `build/roms/vectrex`.

`python3 source/scripts/getroms.py <directory or .zip>` finds them in files that you have, whatever they are called, and puts them in `build/roms/vectrex`. Then `control.py roms` sends them to the board. If the American one isn't there the emulator says so, and waits for it.

## Games

None are here. Some new ones, called homebrew, are free, and say so where their authors have put them.

| | |
| --- | --- |
| `.vec` `.bin` `.gam` `.rom` | What is in the cartridge, from `0000`. Up to 32K |
| The same, 48K or 64K | Two halves, that the program changes between |
| `.zip` | With one of those in it. The first is used |

A cartridge's data starts with `g GCE`. The console plays Mine Storm if it doesn't.

**If a game shows nothing, try another copy of it.** One with `[b]` in its name is bad.
