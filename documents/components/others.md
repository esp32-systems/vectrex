# The rest

- What all the emulators share (the display, USB, storage, network and so on) is a submodule, `source/shared`, from https://github.com/esp32-systems/components. Clone with `--recurse-submodules`, or the build fetches it. A part in `source/components` is used before one that is there.
- `display`, `keyboard`, `hid`, `usb`, `storage`, `archive`, `sound`, `network`, `roms`, `common` and `control` : the same as in the other emulators. `source/runtime` is what stands in for the board on the PC, with SDL3.
- `source/vectrex/main.c` has the options and the main loop, `input.c` the special keys and gamepads, `menu.c` the menu, and `settings.c` what is kept.
- `control` answers `scripts/control.py`, by USB or by TCP. `scripts/machine.py` is what is only for this one.
- A new library part goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.
