# Tests

| Program | What it checks |
|---------|----------------|
| `TiaraSelfTest` | The interaction of all parts: starting, pausing and resetting the console, snapshots, cloned instances (run-ahead), user input. It also checks the bank switching of all cartridge types, the controllers, the detection of the video standard, and the sound. It brings its own small cartridge and is run by `ctest`. |
| `TiaraCompare` | The accuracy of the chips. It runs games on Tiara and Jigo2600 in lockstep and reports the first difference. |

`ctest --test-dir build/Cores/TICore` also runs the scripts of `TiaraHeadless`.

## Comparing games

```
cmake --build build --target TiaraCompare
TiaraCompare [options] <file or folder> ...
```

Folders are searched for cartridges (`.a26`, `.bin`). Duplicates are left out. Use a release build, because the test is slow
otherwise. The options are described by `TiaraCompare --help`.

With `--play`, the test operates the console switches and the controllers. By
default, it uses the ones that match the game. `--controllers` forces a certain
type.

For each game, up to four differences are printed, together with the frame and
the instruction that Tiara was executing:

- **Read:** The first read access that returned a different value. Such a
  difference does not matter if the program ignores the bits in question.
- **Pixel:** The first pixel that differs.
- **Sound:** The first level that differs in one of the two sound channels. The
  levels are compared in every CPU cycle, before they are mixed and resampled.
- **Bus:** The first access with a different address, direction, written value
  or (for write accesses) CPU cycle. The comparison stops here, because both
  programs take different paths from now on.

In addition, the picture in a certain frame (`--frames`) is compared as a whole.
Small vertical offsets are tolerated. With `--expect <n>`, the test fails if
fewer than `n` games show the same picture.

Jigo2600 supports the types 2K, 4K, F8, F6, F4 (with and without Super Chip), F0,
E0, and FE. All others only run on Tiara. The test reports whether they show a
picture. With `--pictures <dir>`, the pictures are saved, so you can check them.

Before the comparison starts, the registers, the timer and the beam position are
copied or aligned, because the reset sequences of both emulators differ. Reads
that the CPU repeats while RDY is low are ignored.

## Cartridges without a picture

- **Bad dumps:** Most of the games concerned are marked with `[b]`.
- **Unsupported types:** Harmony (DPCP, CDF).
- **Multi-game cartridges (2IN1, 4IN1, 8IN1, 32IN1):** Each time the console is
  switched on, the next game starts. The tool only sees the first one.
- **Supercharger (AR):** Some images contain a single later part of a game. They
  show a red screen, because the first part is missing.
- **CompuMate:** This program requires a keyboard with additional hardware.
- **Super Soccer (Digivision):** The program uses the hotspots of two different
  types (02A0/02C0 and FFF8/FFF9). It is unknown how the cartridge worked.
- **Moon Patrol (Shock Vision):** The file has an unusual size, which is why the
  type is not detected.

## Known differences

The games in the archive run identically on both emulators, except for the ones
that use the unstable opcode `LXA #imm` ($AB). Its result varies from chip to
chip (Peddle and Jigo2600 use different constants).

To get there, some mistakes were corrected in Jigo2600:

- **INPT4 and INPT5:** A pressed button was not seen in latched mode.
- **INSTAT:** The wrong edges on PA7 were detected.
- **Unused read addresses ($xE, $xF):** The TIA leaves the lower six data lines
  alone. The original code returned 0 and marked this as a todo.
- **Missiles:** A missile was not locked to its player (RESMP), because the wrong
  pixel of the player was checked. This is visible in Combat.
- **Hotspots:** Reading from a hotspot only switched the bank. On a real cartridge,
  the Rom is accessed as usual. Some games read the byte at this address.
- **Port A:** With paddles and keypads, unused lines were read as 0. The pull-up
  resistors of the PIA keep them at 1.
- **Super Chip:** Writing to the area for reading changed the value on the data bus.
- **Start bank:** Jigo2600 always starts in the first bank. The bank is passed from
  Tiara now, because on real hardware, it is a matter of chance.

Both emulators may share mistakes that this test can't find. In particular, this
has not been verified on a real console:

- The interval timer stops at $80 after it has expired.
- A write to AUDF takes effect with the next cycle of the audio clock. The real
  chip latches the result of the comparison a few color clock cycles earlier.
- A paddle needs 380 lines to charge the capacitor via the highest resistance.
  If it is turned while the capacitor is being charged, the two emulators can
  differ by one line, because Jigo2600 calculates with floating-point numbers.
- The input lines of a keypad change within one line.

## Third-party code

`ThirdParty/Jigo2600` contains the source code of Jigo2600, which is published
under the BSD license (see `COPYING`). It is only used by `TiaraCompare`.
Modified lines are marked with `Tiara:`.
