# Changes

## 1st January 2027 : version 1.3

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.2

- **On the SD card, everything but the ROMs is in `/software/vectrex`**, which was `/vectrex`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/vectrex`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.1

- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.

## 29th December 2026 : version 1.0

- **The first version**, begun on 28th December 2026. A Vectrex : its title and Mine Storm, cartridges, two controllers, sound, the light pen, the 3D Imager, a menu and a debugger. On 29th December the owner tried its main screen and Scramble on the board, and said that they look good.
- 29th December : the 3D Imager's motor is weaker, and its wheel less free, so 3-D Mine Storm doesn't lose control of it. It could stop for ever while its mines were being laid. For red and cyan glasses, what is in the same place for both eyes is now seen by both, as 3-D Mine Storm's ship is.
- 29th December : a cartridge from `-load` isn't kept in `vectrex.cfg`, as it isn't on the storage. It couldn't be found the next time. `usage.md` no longer has F4 and F6 for the debugger, which do nothing here.
