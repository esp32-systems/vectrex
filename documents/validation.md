# What was tried

28th and 29th December 2026, on the PC. **On the board**, on 29th December : the owner said that the main screen and Scramble look good. Mine Storm, Berzerk, Polar Rescue, Spike, Star Trek and Web Wars were then started and played for a few seconds each, by control.py. On 31st December the owner tried it there again, with v1.1, and said that it is fine. The rest of this is about the PC.

## The tests

All pass : `development/tests.md` says what they check.

## Cartridges

315 files, from TOSEC's collection of April 2012. All of them are 32K or less. Every one was run for 3000 frames with buttons and both sticks pressed on the way, and none stopped the emulator.

On 29th December 184 of them, and Mine Storm in the ROM, were chosen from the menu and played by a program : sensible moves, but at random, with all four buttons. These are all of the different ones, but for tunes and most of the other copies. The games in the first table below, Bedlam, Dark Tower, Mail Plane, Pitcher's Duel, Rocket Sledge, Tour De France and Mine Storm had 12000 frames, which is 4 minutes, and the rest 6000. Claude looked at pictures of each, all the way along. It was a build that checks for memory faults, and there were none.

None was played well, or to its end. In Mine Storm only the first field was seen.

### GCE's and Milton Bradley's own, 27

| | |
| --- | --- |
| Were in play, and their things moved | Armor Attack, Berzerk, Blitz!, Clean Sweep, Cosmic Chasm, Fortress of Narzod, Heads Up, Hyperchase, Mine Storm II, Narrow Escape 2-D, Polar Rescue, Pole Position, Rip-Off, Scramble, Solar Quest, Space Wars, Spike, Spinball, Star Castle, Star Hawk, Star Ship, Star Trek, Web Warp, Web Wars |
| Were in play with the 3D Imager, in all three of its views | 3-D Crazy Coaster, 3-D Mine Storm, 3-D Narrow Escape |

Mine Storm, in the ROM, was played until its game was over, and again : mines, explosions, the ship that lays them, and a score of 7195. Scramble got to 4110, Web Wars 3836 and Star Trek 1000. Nothing was scored in Spike or Polar Rescue.

3-D Mine Storm sometimes stopped for ever while its mines were being laid : `development/changes.md`. Since that was put right it was run 40 times, for up to 13600 frames, and didn't.

### The light pen's

In Art Master the pen, moved by `control.py`, chose each of the three parts of its menu, pulled the cross about, and drew. In Melody Master it chose "Music", and in Engine Analyzer one of its boxes. Animaction shows its shapes and its own menu, and wasn't tried further. A real mouse wasn't tried.

### The rest

Prototypes, and new ones by others : all show what they should, as far as can be told by looking, but these.

- Nothing : Dark Tower `[64k]`, which is only the first 8K of the other, and stops after "GAME 1". Song E and Sound1 are only sound. Vectrex Bootstrap Loader and Dual Vectrex Test #2 wait for something to be plugged in. MAME shows nothing for these either, but for Dark Tower's "GAME 1", which is here too.
- Mail Plane `[b]`, the only copy, shows nothing after the number of players is chosen. SAW Gallery 3 shows nothing after any of its six choices. Both are the same in MAME. 3-D Mine Storm `[b]` and one of the bad copies of 3-D Crazy Coaster stay black after a while, and the good ones don't.
- Vectrexians goes on to Mine Storm when its game is over, as in MAME.
- VecFLASH says "Error: BANK=0" after a button, as it is for a cartridge of its own.

Two faults were found by this. CGM Example uses an index byte that isn't in the 6809's manual, and Animaction needs RAM in its cartridge. Both work now.

14 that looked odd were run in MAME 0.289 too, and where MAME had a whole picture it was the same.

## The sound

It was measured, not listened to : the pitch of each voice, and the DAC. The title, Spike and Lines + Digitized Sounds were compared with MAME's for 20 seconds. The loudest note was the same all through the first two, and nearly all through the last, which plays samples with the DAC.

## The controllers

Each button and direction of both was checked by a test program, and buttons and the stick were used in the games above. Space Wars, Rip-Off, Armor Attack and Heads Up were played with the keys of both players at once, for 5000 frames. GCE's own test cartridge showed the right buttons and directions with each choice of "Keys". Gamepads were tried only by a test program, without real ones.

## The menu

Each item was used, and did what it says : the list, with directories and a `.zip`, both of the console's ROMs, the fade, the lines, the 3D Imager, the keys, turbo and the speed. The volume was measured in what goes to the PC's sound. The settings and the cartridge were still there after it was started again. Ctrl-Escape, Ctrl-F1, Ctrl-F12 and the debugger's keys but Tab were used too.

## Speed

On the PC it is about 88 times real speed. On the board it is 1.9 to 3 times, flat out. At real speed all 50 frames are run each second, and 25 to 50 of them are drawn, depending on the game.

## The Windows version

It builds, and under Wine it drew the same pictures of Scramble and Mine Storm, in play, as the Linux one, to the pixel.
