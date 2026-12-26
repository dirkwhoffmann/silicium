# Power Supply

## Description

Selects the frequency and the stability of the emulated mains power.

The power supply of the Commodore 64 does not only provide energy. It also
passes on the rhythm of the alternating current, which drives the
time-of-day (TOD) clocks inside the two CIA chips. The frequency of the power
grid therefore determines how fast these clocks run.

This setting does not affect the speed of the computer or the video standard.

---

## 50Hz and 60Hz

The power grid runs at 50Hz in Europe and in many other parts of the world, and
at 60Hz in North America. Software has to tell the CIA which frequency to
expect. If both values do not match, the TOD clock runs too slow or too fast.

Some programs measure the speed of the TOD clock to find out in which part of
the world the computer is operated.

**Typical systems:** 50Hz for PAL machines, 60Hz for NTSC machines

---

## Stable and Unstable

- **Stable** - All ticks of the TOD clock are equally spaced.
- **Unstable** - The time between two ticks varies slightly and randomly.

The frequency of a real power grid is never perfectly constant. The unstable
variants emulate these fluctuations. They are useful for testing software that
relies on the exact timing of the TOD clock.

---

## Which Setting Should I Choose?

Use **50Hz stable** for a PAL machine and **60Hz stable** for an NTSC machine.
With a stable frequency, the emulator behaves the same way each time a program
is run.
