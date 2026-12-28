# The machine

`source/components/vectrex`. `vec_module.h` is all of it, by what each function starts with.

| | |
| --- | --- |
| `vec_machine.c` `MCH` | Memory, the 6522's pins, and running the 6809, which is included here so that its memory is quick |
| `vec_beam.c` `BEAM` | Where the beam goes, as lists of lines |
| `vec_screen.c` `SCR` | The lists to the display. On the board the other core does it |
| `vec_imager.c` `IMG` | The 3D Imager's wheel, and the colour of the lines |
| `vec_run.c` `MCH` | When to run a frame, speed, turbo, pausing, statistics |
| `vec_cartridge.c` `CAR` | Files and ZIPs |
| `vec_pads.c` `PAD` | The controllers |
| `vec_sound.c` `AUD` | Writes to the sound chip and the DAC, kept with their times, and played by the sound's task |

## Time

There are no frames in a Vectrex. The emulator runs 30000 cycles at a time, a 50th of a second, which is how long the ROM makes a picture last. The keys are read at the start of each.

The 6809 runs until the 6522 would interrupt it, or the 30000 are over. When it reads or writes the 6522, `_Follow()` first goes through everything that timer 1 and the shift register did before that cycle, and `_Pins()` tells the beam and the sound of each change.

## The beam

`vec_beam.c` keeps two sums, X and Y. A change to a voltage, or to what holds or centres the beam, goes in a queue and is done 13 cycles later. Turning it on or off is at once. Between changes it goes straight, so one line is one sum, however long.

- A line that goes on the same way as the last makes that one longer. So a dotted line is a line for each dash.
- A lit beam that is still is a dot, brighter the longer it stays, for 32 cycles or more.
- A slow line is brighter.

Lines are in 16ths of a pixel. 33000 by 41000 of the DAC multiplied by cycles is 576 by 720 pixels.

**A picture ends when the program starts timer 2**, which the ROM's `Wait_Recal` does. One less than 6000 cycles since the last doesn't count, as then the timer is for something else. A program that never does has its pictures cut every 30000 cycles, and then two are shown at full brightness, as either may have only part of it.

There are 8 lists of up to 6000 lines, in a ring. Core 1 draws the newest three. If it is so late that the next would be written over one of them, that next one is lost.

## The light pen and the 3D Imager

Both pull CA1 to 0. For the pen, `vec_beam.c` works out if a lit line went near it, and when. That is done when the program reads the 6522's flags, or 50 cycles later.

The wheel turns as the game drives its motor, and the 6809 stops at each of its edges : the hole, the two eyes, and where the colours change. Then lines have that colour, or aren't kept if they are for the eye that isn't shown. It only turns for a program that sends the motor pulses and allows CA1's interrupt.

**Before anything moves the beam on, `_Follow()` has to have been called for that time**, or what the shift register did is lost.

## The picture

`vec_screen.c` draws 45 bands of 16 lines, each in internal RAM, a byte for a pixel, then copies those of its 16 x 16 tiles that aren't black, or weren't. `../development/plans.md` has why, and what it should cost.

The brightness across a line is in a table, for 16 places in a pixel and 8 slopes. Where two lines are on the same pixel the brighter stays. If any line has a colour, the lowest two bits of each byte are the colour, and six are its brightness.
