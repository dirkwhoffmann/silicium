# Drive Type

## Description

Selects the model of the emulated floppy drive. All models of the 1541 family
use the same disks, store the same amount of data (170 KB per disk side), and
transfer data at the same speed.

The type can only be changed if the drive configuration is set to *Custom*.
Otherwise, it is derived from the installed drive ROM.

---

## Commodore 1541

The original drive, introduced together with the early Commodore 64 models. It
comes in a large case with a built-in power supply.

When the drive loses its position, it moves the head outwards until it hits a
mechanical stop. This causes the infamous rattling noise.

**Typical systems:** Breadbox C64

---

## Commodore 1541C

A revised version in a lighter color, designed to match the C64C. It contains an
additional sensor that informs the drive when the head has reached the outermost
track. With a matching ROM, the drive no longer has to push the head against the
stop.

**Typical systems:** C64C

---

## Commodore 1541 II

The final version of the drive. It comes in a much smaller case and uses an
external power supply. The track sensor of the 1541C is not present.

**Typical systems:** C64C and later

---

## Emulation Notes

In the emulator, the track sensor is the only difference between the three
models. The 1541 and the 1541 II behave identically.

---

## Which Type Should I Choose?

The type should match the installed drive ROM. Select the **1541C** when using
a 1541C ROM and the **1541 II** in all other cases.
