# Hard Drives

## Description

Selects the controller each hard drive is connected to. The controller
determines how the Amiga accesses the drive and which driver is used. It does
not change the contents of the drive.

Controllers that are not available in the selected Amiga model are grayed out.
If a drive is set to such a controller, a warning symbol is shown, and the drive
is connected to the Zorro board instead.

---

## IDE

Connects the drive to the built-in IDE port. The port can operate two drives
and is therefore available for Hd0 and Hd1 only. The driver is part of the
Kickstart ROM.

**Available in:** Amiga 600, Amiga 1200, Amiga 4000

---

## SCSI

Connects the drive to the built-in SCSI port. All four drives can be used. The
driver is part of the Kickstart ROM.

**Available in:** Amiga 3000

---

## Zorro Board

Connects the drive to an emulated expansion board. Each drive is connected to a
board of its own, which contains the driver. This controller does not correspond
to a real product. It was designed for the emulator.

The driver requires Kickstart 1.3 or later. It is made for the
original Commodore ROMs and may not work with replacements such as AROS.

**Available in:** All models

---

## Which Controller Should I Choose?

The **Zorro board** works with all Amiga models and is the best choice in most
cases. Choose **IDE** or **SCSI** if you want to reproduce the original hardware
as closely as possible, or if you run software that accesses the built-in port
directly.
