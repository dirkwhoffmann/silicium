# Joystick Type

## Description

Selects the type of the game controller emulated in each game port. The setting
applies whenever a keyset or a gamepad is connected to the port.

---

## Joystick

A standard digital joystick with four directions and a fire button. A second and
a third button are supported as well, but used by few games only.

**Buttons:** 1 to 3  
**Typical systems:** All Amigas

---

## CD32 Pad

The gamepad of the Amiga CD32. It has seven buttons: red, blue, green, yellow,
rewind, forward, and play.

The red button acts as the fire button and the blue button as the second button.
The remaining buttons are transmitted one after another by a special protocol,
which must be supported by the game.

If you use a modern gamepad, the buttons are assigned as follows:

- **Red** - Lower button
- **Blue** - Right button
- **Green** - Left button
- **Yellow** - Upper button
- **Rewind / Forward** - Left and right shoulder button
- **Play** - Start button

**Buttons:** 7  
**Typical systems:** Amiga CD32

---

## Which Type Should I Choose?

Use the **CD32 pad** for CD32 games and for games that explicitly support it. Use
the **joystick** for everything else. Most games that were written for a
joystick work with the CD32 pad, too, but some of them get confused by the
additional buttons.
