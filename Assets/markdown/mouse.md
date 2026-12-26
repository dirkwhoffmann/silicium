# Mouse

## Description

Selects the device that is emulated when your mouse is connected to one of the
control ports. The Commodore 64 has no built-in mouse support. Each program
brings its own driver, and the selected model must be one the program knows.

---

## Commodore 1350

The Commodore 1350 looks like a mouse but behaves like a joystick. It
translates movements into the four joystick directions, and the left button acts
as the fire button.

It works with all programs that can be controlled with a joystick. The pointer
moves at the speed the program has chosen for the joystick, no matter how fast
the mouse is moved.

**Signal type:** Joystick directions  
**Typical software:** Everything with joystick support

---

## Commodore 1351

The Commodore 1351 is a proportional mouse. It reports its position through the
analog inputs of the control port, which are read by the SID chip. The pointer
follows the mouse precisely.

This is the most widely supported mouse and the best choice for GEOS.

**Signal type:** Position, transmitted via the paddle inputs  
**Typical software:** GEOS and most programs with mouse support

---

## Neos

The Neos mouse is a proportional mouse, too, but uses a different protocol. It
transmits its movements in small portions via the joystick lines. It is not
compatible with the Commodore 1351 and requires software written for it, such
as the drawing program *Cheese*.

**Signal type:** Movement, transmitted via the joystick lines  
**Typical software:** Programs with explicit Neos support

---

## Paddles

Paddles are controllers with a knob and a button. They were sold in pairs, with
both paddles connected to the same control port. In these modes, moving the
mouse turns the knob, and the left mouse button acts as the paddle button.

- **Paddle (POTX)** - Controls the first paddle.
- **Paddle (POTY)** - Controls the second paddle.
- **Paddle (POTX + POTY)** - Controls both paddles at the same time.

---

## Which Model Should I Choose?

- Use the **1351** if the program supports a mouse.
- Use the **1350** if the program only supports a joystick.
- Use the **Neos** mouse if the program explicitly asks for it.
- Use a **paddle** for paddle games. If the game does not react to the first
  paddle, try the second one.
