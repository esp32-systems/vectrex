# What was tried

28th December 2026, on the PC only. **It hasn't been run on the board.** It compiles for it.

## The tests

All pass : `development/tests.md` says what they check.

## Cartridges

315 files, from TOSEC's collection of April 2012. All of them are 32K or less. Every one was run for 3000 frames with buttons and both sticks pressed on the way, and none stopped the emulator.

Claude looked at pictures of 187 : each different one, but not the other copies of the same, nor most of the 60 or so that are a tune and its name. There were two or three pictures of each, after buttons 1 to 4 and the stick were pressed. None was played through, and most were not seen past their first minute.

### GCE's and Milton Bradley's own, 27

| | |
| --- | --- |
| Were in play, and their things moved | Armor Attack, Berzerk, Blitz!, Clean Sweep, Cosmic Chasm, Fortress of Narzod, Heads Up, Hyperchase, Mine Storm II, Narrow Escape 2-D, Polar Rescue, Pole Position, Rip-Off, Scramble, Solar Quest, Space Wars, Spike, Star Castle, Star Hawk, Star Ship, Star Trek, Web Warp, Web Wars |
| Shows its table and the ball, which wasn't launched | Spinball |
| Were in play with the 3D Imager, in all three of its views | 3-D Crazy Coaster, 3-D Mine Storm, 3-D Narrow Escape |

Mine Storm, in the ROM, starts, flies in, and lays its mines.

### The light pen's

In Art Master the pen, moved by `control.py`, chose each of the three parts of its menu, pulled the cross about, and drew. In Melody Master it chose "Music", and in Engine Analyzer one of its boxes. Animaction shows its shapes and its own menu, and wasn't tried further. A real mouse wasn't tried.

### The rest

Prototypes, and new ones by others : all show what they should, as far as can be told by looking, but these.

- Nothing : Dark Tower `[64k]`, which is only the first 8K of the other, and stops after "GAME 1". Song E and Sound1 are only sound. Vectrex Bootstrap Loader and Dual Vectrex Test #2 wait for something to be plugged in. MAME shows nothing for these either, but for Dark Tower's "GAME 1", which is here too.
- VecFLASH says "Error: BANK=0" after a button, as it is for a cartridge of its own.

Two faults were found by this. CGM Example uses an index byte that isn't in the 6809's manual, and Animaction needs RAM in its cartridge. Both work now.

14 that looked odd were run in MAME 0.289 too, and where MAME had a whole picture it was the same.

## The sound

It was measured, not listened to : the pitch of each voice, and the DAC. The title, Spike and Lines + Digitized Sounds were compared with MAME's for 20 seconds. The loudest note was the same all through the first two, and nearly all through the last, which plays samples with the DAC.

## The controllers

Each button and direction of both was checked by a test program, and buttons and the stick were used in the games above. Gamepads were tried only by a test program, without real ones. A second player was tried only by the tests.

## Speed

On the PC it is about 88 times real speed. On the board it isn't known.

## The Windows version

It builds, and under Wine it drew the same picture of Scramble as the Linux one, to the pixel.
