# Floppy Drives

## Description

Selects the type of each connected floppy drive. An Amiga can be operated with
up to four drives. Df0 is the internal drive, and Df1 to Df3 are additional
drives.

The type determines which disks can be inserted.

---

## 3.5" DD

The standard drive of the Amiga. It reads and writes double density disks with
a capacity of 880 KB. Nearly all games and programs were released in this
format.

**Capacity:** 880 KB  
**Typical systems:** All Amigas

---

## 3.5" HD

A drive for high density disks, which store twice as much data. It also accepts
double density disks.

High density disks are supported by later versions of the operating system only.

**Capacity:** 1.76 MB (HD disks) or 880 KB (DD disks)  
**Typical systems:** Amiga 4000

---

## 5.25" DD

Emulates the Commodore A1020, an external drive for 5.25" disks. It was mainly
used to exchange data with PCs. 3.5" disks cannot be inserted into this drive.

**Capacity:** 440 KB in Amiga format, 360 KB in PC format  
**Typical systems:** Amigas with a PC emulator such as the Transformer

---

## Emulation Notes

The additional drives tell the operating system their type. The internal drive
does not. If you want to use HD disks or 5.25" disks, it is best to select the
matching type for Df1, Df2, or Df3.

---

## Which Type Should I Choose?

Use **3.5" DD** unless you have a disk image that requires a different drive.
Some games have problems with additional drives, because each drive occupies
a small amount of memory. If a game refuses to start, try to disconnect all
drives except Df0.
