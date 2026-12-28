# Installing the Vectrex emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows or Linux PC. It needs the console's ROM, which isn't included : `roms.md`. Games are extra.

## Installing it on the board

You need the file `vectrex-board.bin`. You copy it to the board over USB with a program called esptool.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `vectrex-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 vectrex-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 vectrex-board.bin
   ```

When it has finished, the board restarts and runs the emulator.

If you build it yourself, the file is `source/vectrex/build/board/p4/firmware.factory.bin`.

### The ROM, and games

Put the board's SD card in your PC. Make a folder `systems` on it, `roms` in that, and `vectrex` in that, and copy the ROM there as `exec_rom.bin`. Copy games (`.vec`, `.bin`, `.gam`, `.rom`, or `.zip` files with one in each) to `vectrex` itself. Put the card back in the board and restart it. It plays Mine Storm, which is in the ROM. Print Screen opens the menu, which has a list of your games.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\vectrex`. Keep `vectrex.exe` and `SDL3.dll` together.
2. Make a folder `roms` in it, and `vectrex` in that, and copy the ROM there as `exec_rom.bin`.
3. Copy some games (`.vec`, `.bin`, `.gam`, `.rom` or `.zip`) beside `vectrex.exe`.
4. Double-click `vectrex.exe`. It plays Mine Storm, which is in the ROM. Print Screen opens the menu : and Return then shows a list of your games.

`usage.md` has the keys.
