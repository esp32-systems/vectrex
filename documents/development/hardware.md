# The hardware

Where each fact is from is at its end : **I** is Keith Wilkins' `INTERNAL.TXT`, **M** MAME's driver, **V** vecx or vectrexy, **R** the console's own ROM, disassembled, **T** seen by running programs. [sources.md](sources.md) has where they are.

| | |
| --- | --- |
| 6809 | 6MHz crystal, so 1.5MHz (I, M) |
| 6522 | Timers, ports, shift register : all of the picture (I) |
| AY-3-8912 | On the same 1.5MHz. Its port is the buttons (I, M) |
| Memory | 1K, and 8K of ROM (I) |

| Memory | |
| --- | --- |
| `0000` | The cartridge, 32K (I) |
| `8000` | Nothing (I) |
| `C800` | 1K of RAM, twice (I) |
| `D000` | The 6522's 16 registers, all through (I) |
| `D800` | Both the RAM and the 6522. A write goes to both (I) |
| `E000` | Mine Storm (R) |
| `F000` | The ROM's routines, which most games use (R) |

## The 6522

| | |
| --- | --- |
| Port A | The DAC, and the sound chip's data (I) |
| PB0 | 0 joins the DAC to what PB1 and PB2 say (I) |
| PB1, PB2 | 0 Y. 1 the offset of X and Y. 2 brightness. 3 the loudspeaker. Also which stick is compared : player 1's X and Y, player 2's X and Y (I) |
| PB3, PB4 | The sound chip's BC1 and BDIR : 1 read, 2 write, 3 choose a register (I) |
| PB5 | 1 if the stick is more than the DAC (I) |
| PB6 | To the cartridge. An input unless the program changes that, and then it is 1 (I, V) |
| PB7 | 0 moves the beam. Timer 1 does it, for as long as the line's scale (I, R) |
| CA1 | The sound chip's port's bit 7 : player 2's button 4, the light pen or the 3D Imager (I, M) |
| CA2 | 0 puts the beam in the middle (I) |
| CB2 | 0 turns the beam off. The shift register does it, 8 bits of 2 cycles (I, R) |
| Interrupt | The 6809's IRQ (I) |

FIRQ is player 1's button 4 in vectrexy, and MAME says the light pen, if it is in that socket. They may be the same wire.

## The beam

- The DAC is -128 to 127, about 5 volts each way. It always sets X's speed. Y's, the offset and the brightness are each held by a capacitor after PB0 goes back (I).
- The speed is the DAC less the offset, for as long as PB7 is 0 (I, V). MAME adds the offset. The ROM keeps it at 0.
- The screen is about 33000 by 41000, in the DAC multiplied by cycles (V). So `100` for 100 cycles is about a third of its width.
- The analogue parts are about 8.5us, 13 cycles, later than turning the beam on or off (M). With that, text and corners meet (T).
- A brightness of 0 or less is off (I).

## Time

The ROM's `Wait_Recal` waits for timer 2, which it starts at `7530`, 30000 cycles. That is 50 pictures a second. A game that draws more is slower, and nothing is lost (R).

## A cartridge

It begins `g GCE`, then a year, `80`, the address of its music, and its title's size, place and letters. The ROM shows that before it starts it (R).

64K ones have two halves, and PB6 is which (V). None was here to try.

## The light pen

It makes a pulse on CA1 when the lit beam passes it (M). Programs read CA1's flag after each line (T).

## The 3D Imager

- A wheel in front of the eyes, turned by a motor. The sound chip's port's bit 6 drives it when it is 0 (M).
- A hole in it makes bit 7, and so CA1, 0 once a turn. The games have the 6522 interrupt them for that, and keep the wheel in step with their pictures (M, T).
- The right eye sees for the first half of a turn after the hole, and the left for the second (M).
- In each half, the colours are blue from 0, green from 0.1631 and red from 0.3305 of a turn. 3-D Mine Storm's wheel is blue, red from 0.1692, and green from 0.2086 (M).
- How strong the motor is isn't known. Here a still wheel gains 30 turns a second each second, 40 is the most, and a fifth of its speed is lost each second. MAME's guess is 10, 32 and a 25th. With so little lost, 3-D Mine Storm loses control of the wheel : `vec_imager.c` says how (T).

## Animaction

It has 2K of RAM at `2000`, after its 8K of ROM (T : it keeps its variables there).
