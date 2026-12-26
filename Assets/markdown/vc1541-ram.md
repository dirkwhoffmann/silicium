# Extra RAM

## Description

Adds more memory to the emulated floppy drive.

The drives of the 1541 family are small computers with a processor and 2 KB of
memory of their own. This is not enough to hold a complete track, so data has to
be read and transferred sector by sector. Speeder systems such as DolphinDOS
install additional RAM, which allows them to read an entire track in a single
revolution of the disk.

The memory can only be changed if the drive configuration is set to *Custom*.
Otherwise, it is derived from the installed drive ROM.

---

## None

The drive is equipped with the original 2 KB. This is the right choice for all
standard drive ROMs.

---

## $8000 - $9FFF

Adds 8 KB of RAM at address $8000.

**Typical usage:** DolphinDOS 2

---

## $6000 - $7FFF

Adds 8 KB of RAM at address $6000.

**Typical usage:** DolphinDOS 3

---

## $4000 - $7FFF

Adds 16 KB of RAM at address $4000.

**Typical usage:** Modified versions of DolphinDOS 2

---

## Which Setting Should I Choose?

The extra RAM is of no use unless the drive ROM or the running program supports
it. If you are unsure, set the drive configuration to *Derive from ROM*, which
selects the proper setting for all known speeder systems.
