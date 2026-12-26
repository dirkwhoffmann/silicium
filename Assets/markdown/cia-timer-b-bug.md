# Emulate Timer B Bug

## Description

Enables or disables the emulation of the so-called "Timer B Bug", a hardware
defect of the older CIA chips (MOS 6526).

Each CIA contains two timers and an Interrupt Control Register (ICR), located
at $DC0D in the first CIA and at $DD0D in the second. When a timer underflows,
the CIA sets a flag in this register, which tells software what has happened.

---

## How the Bug Works

If a program reads the ICR in the very moment timer B underflows, the read
access and the timer interfere with each other. The flag of timer B (bit 1)
gets lost, and the program never learns that the timer has expired.

Timer A is not affected.

---

## Who Is Affected?

Only programs that read the ICR over and over again while they are waiting for
timer B can run into this problem. Most software uses interrupts or timer A and
behaves the same with either setting.

---

## Which Setting Should I Choose?

- **Enabled** - Matches the older MOS 6526.
- **Disabled** - Matches the newer MOS 8521, which does not have this defect.

Some test programs check for the bug to find out which chip is installed. For
these programs, the setting should match the selected CIA revision.
