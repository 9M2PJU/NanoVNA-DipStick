# DipStick for the original NanoVNA-F (experimental)

This folder is a DipStick build for the original NanoVNA-F: the 4.3 inch unit by BH5HNU / Deepelec,
hardware 2.2, 2.3, 3.1 and 3.2 (the DeepVNA 101). It is **not** for the NanoVNA-F V2 or V3, which
have their own files.

Nobody on the project owns one, so its owners tested it. On the first day V0.1 ran on six units,
hardware 2.3, 3.1 and 3.2 (the DeepVNA 101): calibration, a 50 ohm load, and antennas compared
against a RigExpert, another NanoVNA and the stock firmware. V0.2 adds the knob and the battery
gauge on hardware 3.2, and two 3.2 units passed every check of its last test. Reports and photos
are in [issue #52](https://github.com/HamRadioDude/NanoVNA-DipStick/issues/52).

## The two files

| File | What it is |
|---|---|
| `NanoVNA-F_DipStick-V0.2.bin` (`make dipstick`) | DipStick itself: the same screens as the F V2 build, 50 kHz to 1.3 GHz. Experimental. |
| `NanoVNA-F_DipStick-check-1.bin` (`make`) | The hardware check: starts, draws one screen, reports what it finds. Does not measure, writes nothing. |
| `NanoVNA-F_DipStick-probe-3.bin` (`make probe`) | The hardware probe, for boards wired differently from the maker's public source: it puts the processor's weak pull-up, then pull-down, on every pin the firmware does not use, and shows which pins are held high or low from outside and which change while the knob is turned. It also reads the battery pin with PA15 low and high. It writes nothing. |
| `NanoVNA-F_DipStick-start-test-1.bin` (`make start`) | The start test, for units where DipStick shows nothing after the update (hardware 3.1 with bootloader v2.0.1 and LCD:0077): one long beep says the bootloader started the file, then it tries the screen three ways, with 1, 2 and 3 beeps. It writes nothing. |

## What is known, and what is not

Confirmed by the check file on real units: the clock crystal, the processor (STM32F103VE, 512 KB),
the screen (ID `00 80 00`, left as the bootloader set it up), the three keys, the pressure touch
screen, and that the signal source and the receiver chip answer.

Confirmed by V0.1 on real units: the readings, on HF, VHF/UHF and around 915 MHz. One owner's
20m antenna read 1.27 at 14.043 MHz on DipStick and 1.26 at 14.043 MHz on a RigExpert.

- The battery gauge: V0.2 reads it the way the stock firmware does on hardware 3.2. On other
  hardware, please say in issue #52 if it reads wrong.
- Hardware 2.2 has run V0.1 on one unit.
- On one unit the colors come out inverted: a black background with green keys. If yours does,
  run the check file and post a photo of its screen in issue #52, so the next version can set
  that screen up right.
- Hardware 3.1 units whose bootloader says v2.0.1 and asks for `update2.bin` have a different
  processor (STM32F205) and need a port of their own.
- No USB link to PC programs, and no call sign from the update drive.
- The backlight stays as the bootloader leaves it.

At start-up the build shows a "Signal check" line with two levels in dB. Please include it in
reports: it tells us whether the two receiver channels are alive.

## Trying it, and going back

1. First make sure you can put the stock firmware back: do one stock update and see the unit come
   back. Do not try this before that.
2. Rename the file to `update.bin`.
3. Hold the middle key while switching on. The unit shows up as a drive.
4. Copy `update.bin` to the drive, then switch off and on.
5. To go back: the same steps with the stock `update.bin` and `update.all`.

DipStick keeps its settings and calibrations at `0x0803C000`, a part of the flash the stock
firmware does not use (it keeps its own at `0x08078000`). The bootloader is never written.

## Where the code comes from

- `si5351_f.c`, `si5351_f.h` and `aic3204_f.c` are the maker's own drivers, from
  <https://github.com/flyoob/NanoVNA-F> (GPL v3, by BH5HNU, built on edy555's NanoVNA). Only their
  include lines were changed. Thank you to BH5HNU for publishing the source: this port would not
  exist without it.
- `rf_f1.c` is new: the chip bus, the sample stream from the codec, and one reading computed the
  maker's way.
- Everything else is shared with the F V2 port (`../NANOVNA_F_V2`), under `DT_F1`: the stock clock
  plan (12.288 MHz x 6), the buzzer pin held low, and a 1 to 1.3 GHz calibration range in place of
  the F V2's 1 to 3 GHz.
