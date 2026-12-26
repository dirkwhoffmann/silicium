# RAM Pattern

## Description

Selects the contents of the main memory at power-up.

When a real Commodore 64 is switched on, its memory is not empty. The memory
chips start up with a more or less regular pattern of zeroes and ones, which
depends on the manufacturer of the chips and varies between machines. The
pattern is written only when the computer is switched on. A normal reset
preserves the memory.

Properly written software initializes all memory before using it. Some programs
forget to do so, though, and only work if certain memory cells contain the
expected values.

---

## VICE

Uses a pattern known from the VICE emulator. Pairs of $00 bytes alternate with
pairs of $FF bytes, and the pattern is inverted in every other 16 KB block. This
is the default setting.

---

## CCS

Uses the pattern of the CCS64 emulator, in which 64 bytes with value $FF
alternate with 64 bytes with value $00.

---

## Zeroes

Fills the entire memory with $00.

---

## Ones

Fills the entire memory with $FF.

---

## Random

Fills the memory with random values that are different each time the computer is
switched on. Real hardware is not as random as this, but the setting is useful
for finding programs that use memory without initializing it.

---

## Which Pattern Should I Choose?

Keep **VICE** unless a program misbehaves. If a program crashes or shows garbage
on some starts, try another pattern.
