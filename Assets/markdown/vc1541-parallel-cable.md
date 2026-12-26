# Parallel Cable

## Description

Adds a parallel cable between the user port of the Commodore 64 and the floppy
drive.

Normally, the C64 and the drive communicate over the serial bus, which transfers
a single bit at a time and is notoriously slow. A parallel cable transfers a
whole byte at once. It was a popular modification and is the basis of many
speeder systems and copy programs.

The cable can only be changed if the drive configuration is set to *Custom*.
Otherwise, it is derived from the installed drive ROM.

---

## None

No cable is installed. All data is transferred over the serial bus, as in an
unmodified drive.

---

## Standard

Connects the user port to a free port of an interface chip that is already
present in the drive (VIA 1). Most speeder systems use this type of cable.

**Typical usage:** SpeedDOS, DolphinDOS 2

---

## Dolphin

Connects the user port to an additional interface chip (PIA) inside the drive,
which appears at address $5000.

**Typical usage:** DolphinDOS 3

---

## Which Cable Should I Choose?

A parallel cable has no effect unless it is supported by software. A speeder
system usually requires both a matching ROM in the drive and a matching Kernal
ROM in the C64.

If you are unsure, set the drive configuration to *Derive from ROM*, which
selects the proper cable for all known speeder systems.
