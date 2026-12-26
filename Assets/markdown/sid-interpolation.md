# Interpolation

## Description

Selects the method for converting the output of the emulated SID chip into a
digital audio stream.

The SID runs at the clock speed of the Commodore 64 and produces about one
million values per second. The audio hardware of your computer expects far
fewer, typically 44,100 or 48,000 per second. The interpolation method
determines how the smaller number of samples is computed from the larger one. It
affects the sound quality and the processor load.

---

## Nearest

Picks the value closest in time and ignores all others. This method is the
fastest one, but high-pitched tones may be accompanied by audible distortions
(aliasing).

**Quality:** Low  
**Processor load:** Low

---

## Interpolate

Computes a weighted average of the two closest values. This method sounds
noticeably cleaner and is the default setting.

**Quality:** Good  
**Processor load:** Medium

---

## Resample

Applies a digital filter to a large number of values. The filter removes the
frequencies that cannot be represented in the audio stream. This method is the
most accurate one and requires the most computing power.

**Quality:** Best  
**Processor load:** High

---

## Which Method Should I Choose?

**Interpolate** is a good compromise for everyday use. Choose **Resample** if
you want the best sound quality and your computer is fast enough. Choose
**Nearest** only if the emulator is struggling to run at full speed.
