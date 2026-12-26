# Serial Port

## Description

Selects the device that is connected to the serial port of the Amiga. The serial
port was mainly used for modems, for linking two computers, and for music
equipment. Developers also use it to print debug messages.

---

## No Device

Nothing is connected. All transmitted data is lost.

---

## Null Modem

Connects the Amiga to the outside world. With this setting, data is exchanged
over a network connection, so you can link the Amiga to a terminal program or
another machine.

This device requires the *Serial Port Server*, which has to be enabled in the
*Server* panel.

---

## Loopback

Emulates a loopback cable, which feeds all transmitted data back into the
Amiga. This device is used by diagnostic programs to test the serial port.

---

## RetroShell

Prints all text sent by the Amiga in RetroShell, the built-in console of the
emulator. This is a simple way to read the debug messages of a program or of the
Kickstart ROM.

---

## Commander

Similar to *RetroShell*, but the received text is typed into the console and
executed line by line. This allows a program running inside the Amiga to control
the emulator.

Only use this device with programs you trust.

---

## MIDI

Emulates a MIDI interface, which lets you use the Amiga with music equipment and
music software. The Amiga is connected to the first MIDI output and the first
MIDI input found on your computer. MIDI devices should be connected before the
option is selected.

This device is available on macOS only.

---

## Which Device Should I Choose?

Select **No device** unless you need one of the features described above.
