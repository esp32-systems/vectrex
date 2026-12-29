# Where it has got to

For whoever picks this up. Read it first, then `plans.md`.

**It works on the PC.** The title, Mine Storm, and nearly every cartridge that was tried : `../validation.md`. On the board, the owner okayed the main screen and Scramble on 29th December 2026. Mine Storm, Berzerk, Polar Rescue, Spike, Star Trek and Web Wars were then played there with the version for release, at full speed.

## What is next

1. When the owner says that the board can be used : does it keep up in the others ? `control.py cores` has how busy each core is, and the log how long a picture takes to draw. `plans.md` has what was expected. Star Castle `[b]`, Vectrexians and Pythagorian Theorem draw the most lines.
2. Listen to it, and try real gamepads.
3. `../todo.md`.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time.
- **No ROM or games are in the repository, nor pictures of them.** The owner's are for testing only.
- MAME may be run to compare with. Its source, and other emulators', may be read for facts, but not copied.

## Things that would catch you out

- `emulator.make` builds with 5 jobs, whatever you say to `make`.
- The 6809's time inside an instruction matters : `cpu->remaining` has to be right at each access, or lines are the wrong length and don't meet.
- The ROM's `F192` waits for timer 2, so that is where a picture begins. A cartridge can use timer 2 for something else.
- Mine Storm's random numbers never change if `C87E` and `C87F` are both 0. The ROM never sets them.
- The 3-D games show nothing until about frame 1000, and nothing at all if player 2's button 4 is held.
- MAME's snapshots often have half a picture.
- The drawing has a task of its own on the board, and none on the PC. A fault between them only shows on the board.
- `BEAMGet()` counts pictures from the beginning, and only the last 8 are there.
- The menu is drawn over the picture, so nothing should draw while it is open : `MCHDrawNextFrame()` waits for that.
