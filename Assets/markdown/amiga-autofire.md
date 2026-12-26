# Autofire

## Description

Presses the fire button repeatedly, so you don't have to. The settings apply to
both game ports.

---

## Continuous Fire

If burst mode is disabled, the fire button works like a switch. Press it once to
start firing and press it again to stop.

---

## Burst Mode

If burst mode is enabled, each press of the fire button releases a limited
number of shots. The number is set in *bullets per burst*. Pressing the button
again while a burst is in progress refills the magazine.

---

## Delay

The delay determines the firing rate. It specifies for how many frames the
button is held down, and for how many frames it is released before the next shot
is fired. A smaller value results in a higher rate.

A PAL Amiga displays 50 frames per second. This leads to the following rates:

- **Delay 1** - 25 shots per second
- **Delay 5** - 5 shots per second (default)
- **Delay 25** - 1 shot per second

On an NTSC Amiga, which displays 60 frames per second, the rates are 20 percent
higher.

---

## Which Settings Should I Choose?

Start with the default delay. If the game misses shots, increase the delay.
Many games limit the number of shots on the screen or check the button only every
few frames. In these games, a very small delay has no benefit.
