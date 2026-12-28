# The chips

## `cpu6809`

The CoCo's. `cpu_execute.h` is included by the machine, which says how to read and write. `cpu6809/debugger` is its part of the debugger.

These are different here :

- **`remaining` is right at each access.** The machine works out the cycle that a byte is read or written in from it, as the beam depends on that. Before, it was only right at the end of an instruction.
- **The index byte `8F` is an address**, as `9F` is without the brackets. It isn't in the manual, but a program uses it.
- The tests don't need `lwasm`, as its listings are kept.

## `via`

The 6522, the Oric's. It isn't run each cycle : it works out what it would be when it is asked. `VIACyclesToOutput()` is new : how long until timer 1 or the shift register changes a pin, which here moves or lights the beam.

## `ay8912`

The Oric's, with nothing changed. Its port is the buttons.
