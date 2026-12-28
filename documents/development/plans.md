# Plans

## What was asked for

The owner, 28th December 2026 : a Vectrex, GCE's and Milton Bradley's console with its own vector display, like the other emulators.

- The 6809 with its cycles right, the 6522, the AY-3-8912, and the analogue beam.
- The cartridges of the TOSEC file, joysticks, sound, menu, settings, debugger, `control.py`, a second joystick, tests and documents. The light pen and the 3D Imager only if the rest is done.
- On the PC only for now. It must build for the board, but nothing may be run there.
- No ROMs, games or overlays in the repository.

## The picture

There are no pixels in a Vectrex. Its program moves a beam by setting voltages, and turns it on and off.

**Core 0 makes a list of lines.** Nothing is done for each cycle.

1. The beam only changes what it is doing when the 6809 writes to the 6522, when timer 1 ends (which stops the beam), or when a bit leaves the shift register (which turns it on or off). Between those it goes in a straight line at a steady speed.
2. So at each of those the beam is moved on to that time, in one sum. If it was lit, that is a line : two ends and a brightness. One that goes on from the last, the same way and as bright, makes that one longer.
3. The analogue parts are later than the 6522's outputs : the changes to the voltages, and starting, stopping and centring the beam, are put in a small queue, and used some cycles after. Turning the beam on or off is at once.

**What a picture is.** The Vectrex has no frames, but nearly all programs begin each picture by starting timer 2. That ends one list and starts another. If that doesn't happen for a while, or happens too often, a list ends after 30000 cycles (the usual length).

**Core 1 draws the lists**, when one is finished, into the frame buffer.

1. The lists of the last few pictures are kept, and drawn together, each older one dimmer : that is the fade. It is worked out from the lists, not from the frame buffer, as reading PSRAM is slow.
2. The display is done in bands of 16 lines. A band's brightness, one byte for each pixel, is in internal RAM. Lines are drawn there with soft edges and a slight glow, keeping the brighter where two cross.
3. The band is in tiles, 16 x 16. Only tiles that have something in them, or had in the last picture, are turned to colours and written to the frame buffer. Most of the screen is black, and costs nothing.
4. It isn't waited for. If a list is finished before the last is drawn, it is only remembered.

It is 576 x 720 of the display's 1280 x 720, upright, in the middle.

### What it should cost on the board

These are sums, not measurements. The board's cores run at 360MHz.

| | A usual picture | A very full one |
| --- | --- | --- |
| Lines in it | 150 | 1500 |
| Core 0 : the sums for them, at 300 cycles for each event | 1% | 8% |
| Core 1 : pixels along the lines, of 3 lists | 15000 | 60000 |
| at 40 cycles for each | 1.7ms | 6.7ms |
| Core 1 : tiles written | 400 | 1200 |
| at 256 pixels of 8 cycles, with the PSRAM | 2.3ms | 6.8ms |
| Core 1, of the 20ms of a picture | 20% | 68% |

The 6809 at 1.5MHz should take about 15% of core 0, from the CoCo's.

Of the 315 cartridges tried, a picture had 161 lines or fewer in half, 608 in nine tenths, and 1843 in the most.

What they assume : that writing to PSRAM through the cache keeps up while the display reads it (the other emulators do), and that the band and its tables fit in internal RAM (about 20K).

## Phases

- [x] The framework, copied and renamed. `testdisplay` builds
- [x] The 6809, tested, with the time of each access right
- [x] Memory, the 6522, the beam and the picture : **done when** the title shows
- [x] Joystick and buttons : **done when** Mine Storm can be played
- [x] Sound
- [x] Cartridges, and the menu with their list
- [x] Settings, debugger, `control.py`, the second joystick
- [x] Tests
- [x] A good number of cartridges, their pictures looked at
- [x] It compiles for the board
- [x] The documents
- [x] The light pen
- [x] The 3D Imager

## What is reused

Commits and licences are in [sources.md](sources.md). The framework is the ColecoVision's, the 6809 the CoCo's, and the 6522 and AY-3-8912 the Oric's. `vectrex` is new.

## Decisions

- Speed is in "frames" of 30000 cycles, 50 a second, as that is how long most programs make a picture. `-frames` and `control.py run` count those.

## Put off till later
