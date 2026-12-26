# SID Engine

## Description

Selects the software component that emulates the SID chip and generates the
sound of the Commodore 64.

The engine is not to be confused with the SID revision. The revision determines
which chip is emulated (MOS 6581 or MOS 8580), whereas the engine determines how
the emulation is carried out.

---

## ReSID

ReSID was written by Dag Lem and is one of the most accurate SID emulations
available. It reproduces the chip cycle by cycle, including the voices, the
envelope generators, and the analog filter, and supports both the MOS 6581 and
the MOS 8580.

ReSID is currently the only available engine.
