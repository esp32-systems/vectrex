# Using it

It is a Vectrex : a 6809 at 1.5MHz, a sound chip, two controllers with a stick and four buttons, and a screen of its own that draws lines, not dots.

## On a PC

```
make -C source/vectrex emulator
build/vectrex -load game.vec
```

It needs a C compiler, CMake, SDL3, and the console's ROM : [roms.md](roms.md). `build/vectrex --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | A cartridge on the storage |
| `-load <file>` | One from anywhere on the PC |
| `-rom <n>` | 0 the American console's ROM, 1 the international |
| `-fade <n>` | How long lines stay : 0 not at all, 1 short, 2 usual, 3 long |
| `-glow <n>` | 0 sharp lines, 1 a slight glow, 2 strong |
| `-imager <n>` | The 3-D games : 0 one eye, 1 both, 2 for red and cyan glasses |
| `-pen <x>,<y>` | Hold the light pen there, for tests |
| `-turbo` | As fast as it can go |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-press <text>` | Hold controllers' buttons, for tests. `--help` has an example |
| `-frames <n>` `-screenshot <file>` `-dump <file>` `-lines <file>` `-samples <file>` | Run for so long, then save the picture, the memory, the lines or the sound |
| `-storage <dir>` `-headless` `-control [port]` `-debug` | Where the "SD card" is, no window, `control.py`, and start in the debugger |

## Starting a game

With no cartridge it shows its title for 10 seconds, and plays **Mine Storm**, which is in its ROM. Button 4 starts it.

Other games are `.vec`, `.bin`, `.gam` or `.rom` files, or a `.zip` with one in it. On the board's SD card, put them in `/software/vectrex`. On a PC, they can be anywhere below the directory that it is started from, which is its "SD card".

Ctrl-F11 opens the menu, and "Cartridge" has a list of them. A letter goes to the next name that starts with it. The game that was in is there again the next time.

Many games then ask for the number of players, and which game. Button 1 usually changes the first, 2 or 3 the second, and 4 starts.

## The controllers

| | Player 1 | Player 2 | A USB gamepad |
| --- | --- | --- | --- |
| Stick | Arrows | W A S D | Its pad, or left stick |
| 1 | Z | G | The top button, or the left shoulder |
| 2 | X | H | The left button |
| 3 | C | J | The right button |
| 4 | V, or the space bar | K | The bottom button, or the right shoulder |

A gamepad's stick goes everywhere that a real one does. Keys push it all the way.

"Keys" in the menu changes the two players over, or turns the keys off. The first USB gamepad is player 1, and works as well as the keys.

## The light pen

**The mouse is the pen**, and it is on the glass while its left button is down. A small cross shows where it is. It is for Art Master, Animaction, Melody Master and Engine Analyzer. In Art Master's "Sketch", pull the cross with the pen while you hold button 1, and it draws.

## The 3-D games

3-D Mine Storm, 3-D Narrow Escape and 3-D Crazy Coaster were for the 3D Imager, goggles with a coloured wheel that a motor turned. It is always plugged in here. After the title nothing is shown for about 5 seconds, while the wheel gets to its speed.

"3D Imager" in the menu is what you see : one eye's picture in its colours, both together, or red for the left eye and cyan for the right, to look at with such glasses.

Player 2's button 4 can't be used with either : it is the same wire.

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-Escape | Turn it off and on |
| Ctrl-F1 | Its reset button, which goes back to the title |
| Ctrl-F12 | Turbo |

## The menu

Arrow keys move and change, and Return chooses. What you choose is kept in `vectrex.cfg`, which is in `/software/vectrex` on the board.

- **Console's ROM** : the American, or the international if you have it. Turn it off and on to use it.
- **Fade** : how long lines stay after they were drawn. "None" flickers in games that don't draw everything each time.
- **Lines** : sharp, or with a slight or strong glow.
- **3D Imager** : what is shown of the 3-D games.
- **Turbo** is as fast as it can go. **Volume**, and **Speed**.

## The debugger

Scroll Lock stops it, and shows the instructions, registers and memory. Its keys are the same in all of these emulators.

| | |
| --- | --- |
| Scroll Lock | Stop, and go on |
| F5 or Escape | Go on |
| F7, F8 | One instruction, or over a `jsr` |
| F9 | A breakpoint at the address at the top, or none |
| F1 | Its reset button |
| F2 | Back to the PC |
| 0 to 9, A to F | Type the address of the instructions. With Shift, of the memory |
| Up, Down | The memory shown, a screenful back or on |
| F3 | The cartridge's memory. Again : as the processor sees it |
| Tab | Hold it to see the game |

| | |
| --- | --- |
| `BEAM` | Where it is, in pixels from the left and top of the picture |
| `PORTS` | The 6522's ports A and B |
| `T1` `T2` | Its timers. `ACR PCR`, and `IFR IER` |
| `picture` | How many have been finished |
| `stick` | Player 1's |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts games, presses buttons, takes pictures, lists the lines, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
