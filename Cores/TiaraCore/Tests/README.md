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

- **RSYNC** is not emulated by Tiara yet. Most games write to this register once
  when they clear the memory. Use `--ignore-rsync` to turn it off in Jigo2600,
  which brings the other differences to light.
- **Open bus bits:** The TIA drives only some of the data lines. The others keep
  the value of the previous access. Tiara only remembers written values.
- **GRP0, GRP1, NUSIZ0 and NUSIZ1** are written too early by Tiara.
- **Missiles:** The first pixel after releasing a missile from its player
  (RESMP) differs in some games (e.g., Combat with `--play`).
- **INPT4 and INPT5:** A pressed button is not seen by Jigo2600 in latched mode.
  Tiara is right.

## Third-party code

`ThirdParty/Jigo2600` contains the source code of Jigo2600, which is published
under the BSD license (see `COPYING`). It is only used by `TiaraCompare`.
Modified lines are marked with `Tiara:`.
