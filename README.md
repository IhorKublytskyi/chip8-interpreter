# CHIP-8 Emulator

A CHIP-8 interpreter written in C from scratch as a learning project.
It emulates the original COSMAC VIP behaviour and uses [raylib](https://www.raylib.com/) for graphics, input and sound.

![IBM logo running in the emulator](docs/screenshot.png)

## Features

- All original CHIP-8 instructions except `0NNN`
- 64×32 display, scaled up in a window
- 16-key keypad mapped to the left side of a PC keyboard
- Delay and sound timers at 60 Hz, with a generated beep
- COSMAC VIP quirks: VF reset, memory increment, display wait, sprite clipping, shifting via VY, jump with V0
- Readable error messages with the address and opcode of the failing instruction

## Building

You need `gcc`, `make` and raylib.

On Fedora:

```sh
sudo dnf install gcc make raylib-devel
```

Then:

```sh
make release   # optimised build
make debug     # build with AddressSanitizer and UBSan
make clean     # remove the binary
```

## Usage

```sh
./main path/to/rom.ch8
```

Close the window to quit.

## Controls

The CHIP-8 keypad is mapped to the left block of the keyboard:

```
CHIP-8        Keyboard
1 2 3 C       1 2 3 4
4 5 6 D       Q W E R
7 8 9 E       A S D F
A 0 B F       Z X C V
```

Every game uses its own keys, so you may need to try a few.

## Tests

The project uses [Timendus' CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite).

```sh
make test
```

This builds the debug version and runs every ROM in `tests/` one after another.
The tests are visual: each one draws its results on screen, so check them yourself and close the window to move on.

Current results:

| Test | Result |
|---|---|
| 1-chip8-logo | ✓ |
| 2-ibm-logo | ✓ |
| 3-corax+ | ✓ |
| 4-flags | ✓ |
| 5-quirks (CHIP-8 mode) | ✓ |
| 6-keypad | partial: `FX0A` fires on key press, not on release |
| 7-beep | ✓ |
| 8-scrolling | ✗ not supported (SUPER-CHIP / XO-CHIP only) |

## Not supported

- SUPER-CHIP and XO-CHIP extensions
- `0NNN` (calls native COSMAC VIP machine code); the emulator stops with an error if a ROM uses it
- `FX0A` key-release quirk: on the COSMAC VIP the instruction finished when the key was released; here it finishes as soon as a key is pressed

## Project structure

```
src/main.c      emulator core: memory, CPU, instructions, main loop
src/ui.c/.h     raylib layer: window, drawing, keyboard, sound
run_tests.sh    runs all test ROMs in order
Makefile        build targets
```

The emulator core does not depend on raylib: it only fills a display array, reads a keypad array and tells the UI whether to beep.

## Credits

- [Guide to making a CHIP-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/) by Tobias V. Langhoff
- [CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite) by Timendus
- [raylib](https://www.raylib.com/) by Ramon Santamaria
