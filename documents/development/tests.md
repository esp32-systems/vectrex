# The tests

`make -C source/tests/vectrex` needs `build/vectrex`, and nothing else : not even the ROM, as it has a small one of its own. It takes a few seconds. `run.py` checks :

- Memory : the RAM and the 6522 in each place, that ROM can't be written, and timer 2 against the 6809's cycles.
- The beam : how long lines are, which way they go, the offset, brightness, moving while it is off, and the shift register's dashes to the cycle.
- The light pen, near a line and away from it, and the 3D Imager's wheel and colours, with what both eyes see in the same place.
- The picture : a line's middle and edges, one at 45 degrees, and the fade.
- The sound : each voice's pitch, all three at their loudest, and the DAC.
- Every button and direction of both controllers, the FIRQ and CA1.
- Files : small ones repeated, 64K in two halves, `.zip`, each kind of name, Animaction's RAM, and rubbish.

`gamepad.c` checks gamepads and the mouse, without them.

`make -C source/components/cpu6809/test` checks the 6809 : what instructions do, the cycles of 1607 against `lwasm`'s, the cycle that each access is in, interrupts, and the disassembler.

## Trying a game

```
build/vectrex -headless -speed 0 -frames 1300 -load game.vec -press "700:4 710:- 1000:r4" -screenshot 1.ppm
```

The title is over by frame 500, and the game's own by about 700.

## Comparing with MAME

`mame vectrex -cart game.bin`, with `vectrex.zip`. Its snapshots often have only part of a picture, as it draws while the program does. `-wavwrite` saves its sound.
