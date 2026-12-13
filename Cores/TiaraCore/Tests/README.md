# Tests

| Program | What it checks |
|---------|----------------|
| `TiaraSelfTest` | The interaction of all parts: starting, pausing and resetting the console, snapshots, cloned instances (run-ahead), user input. It brings its own small cartridge and is run by `ctest`. |
| `TiaraCompare` | The accuracy of the chips. It runs games on Tiara and Jigo2600 in lockstep and reports the first difference. |

`ctest --test-dir build/Cores/TiaraCore` also runs the scripts of `TiaraHeadless`.

## Comparing games

```
cmake --build build --target TiaraCompare
TiaraCompare [options] <file or folder> ...
```

Folders are searched for cartridges with 2 KB or 4 KB (`.a26`, `.bin`).
Duplicates are left out. Use a release build, because the test is slow
otherwise. The options are described by `TiaraCompare --help`.

For each game, up to three differences are printed, together with the frame and
the instruction that Tiara was executing:

- **Read:** The first read access that returned a different value. Such a
  difference does not matter if the program ignores the bits in question.
- **Pixel:** The first pixel that differs.
- **Bus:** The first access with a different address, direction, written value
  or (for write accesses) CPU cycle. The comparison stops here, because both
  programs take different paths from now on.

In addition, the picture in a certain frame (`--frames`) is compared as a whole.
Small vertical offsets are tolerated. With `--expect <n>`, the test fails if
fewer than `n` games show the same picture.

Before the comparison starts, the registers, the timer and the beam position are
copied or aligned, because the reset sequences of both emulators differ. Reads
that the CPU repeats while RDY is low are ignored.

## Known differences

The games in the archive run identically on both emulators, except for the ones
that use the unstable opcode `LXA #imm` ($AB). Its result varies from chip to
chip (Peddle and Jigo2600 use different constants).

To get there, some mistakes were corrected in Jigo2600:

- **INPT4 and INPT5:** A pressed button was not seen in latched mode.
- **INSTAT:** The wrong edges on PA7 were detected.
- **Unused read addresses ($xE, $xF):** The TIA leaves the lower six data lines
  alone. The original code returned 0 and marked this as a todo.
- **Missiles:** Jigo2600 has two models of the movable objects. The comparison
  uses the explicit one, which follows the circuit. The fast missile draws other
  pixels after it was released from its player (RESMP), e.g. in Combat.

Both emulators may share mistakes that this test can't find. In particular, this
has not been verified on a real console:

- The interval timer stops at $80 after it has expired.

## Third-party code

`ThirdParty/Jigo2600` contains the source code of Jigo2600, which is published
under the BSD license (see `COPYING`). It is only used by `TiaraCompare`.
Modified lines are marked with `Tiara:`.
