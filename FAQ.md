# DipStick FAQ

The questions that come up most in the YouTube comments and in Issues. The
manuals go deeper: [H4](doc/DipStick-User-Manual.pdf),
[2.8" H (Lite)](doc/DipStick-Lite-User-Manual.pdf),
[NanoVNA-F V2](doc/DipStick-FV2-User-Manual.pdf).

## Which NanoVNA do I need?

| Your unit | What to install | Status |
|---|---|---|
| 4" **NanoVNA-H4** | DipStick (`NanoVNA-H4_DT-x.y.bin`) | The main version |
| 2.8" **NanoVNA-H** | DipStick Lite (`NanoVNA-H_DipStick-Lite-x.y.bin`, or the `-smith` file) | Full release from Lite 0.15; the chip is nearly full |
| SYSJOINT **NanoVNA-F V2**, Rev.D board | DipStick for the F V2 (`NanoVNA-FV2_DipStick-Vx.y.bin`) | Experimental |
| SYSJOINT **NanoVNA-F V2**, Rev.C board | Its own file (`NanoVNA-FV2-RevC_DipStick-Vx.y.bin`) | Experimental; tested on one unit |
| SYSJOINT **NanoVNA-F V3** | `NanoVNA-FV3_DipStick-Vx.y.bin` | Experimental; has run on two owners' units. For owners willing to test: [read this first](NANOVNA_F_V2/README.md#nanovna-f-v3-experimental-build) |
| Original **NanoVNA-F** / **DeepVNA 101** (BH5HNU / Deepelec), hardware 2.2, 2.3, 3.1, 3.2 (not 3.1 units with bootloader v2.0.1) | `NanoVNA-F_DipStick-Vx.y.bin` | Experimental; ran on six owners' units. [Read this first](NANOVNA_F/README.md) |
| **NanoVNA V2_2**, such as the Zeenko **SAA-2N** | [ukbodypilot's port](https://github.com/ukbodypilot/NanoVNA-V2-DipStick) | Unofficial; report its bugs there |

The files are on the [Releases](../../releases) page. The H4 file gives an H a
blank screen and the other way round, so check the name before you flash.

## Will it run on my LiteVNA, VNA Air or another model?

Not yet, unless it is in the table above. The LiteVNA 64 has a first test file
([V0.1 test 1](../../releases/tag/litevna64-0.1-test1); reports in
[issue #25](../../issues/25)). Each board needs its own port, and a port needs someone with that
unit to test it. Look in [Issues](../../issues) for your model: if it is there,
add a thumbs-up or offer to test; if not, open a feature request.

## Does DipStick Lite run on the NanoVNA Gecko?

On one unit so far, yes. The Gecko is a small clone with the same processor as
the 2.8" NanoVNA-H (STM32F072C8). trebor-56 installed
[DipStick Lite 0.16](../../releases/tag/lite-0.16) on his, and it starts and
calibrates on HF ([issue #316](../../issues/316)). It has not been fully
tested, so treat it as experimental.

The catch is update mode. On his Gecko, holding the jog in while switching on
did nothing, and there is no menu for it. Under the battery connector are two
small pads, the BOOT0 jumper. With those joined while the unit is switched on, the
screen stays white and the computer sees "STM32 BOOTLOADER". From there the
install is the same as for the 2.8" H ([INSTALL-Lite.md](INSTALL-Lite.md)).

Opening the case and joining pads on the board is at your own risk. Take care
around the battery. If you try it on a Gecko, please add what you find to
issue #316.

## Is there a version for the tinySA?

Yes: [SpecStik](https://github.com/HamRadioDude/SpecStik), for the tinySA and
tinySA Ultra. It is an early pre-release and needs testers.

## Is it free?

Yes. DipStick is open source under the GPL, version 3 or later, like the
NanoVNA-D firmware it is built on. Builders and sellers may install it on the
units they sell, as long as they pass it on under the same licence and say
where the source is.

## Can flashing brick my NanoVNA?

On the H4 and the H, no. The update (DFU) mode is built into the chip and
cannot be erased, so a flash that goes wrong can always be redone: hold the
jog button in while switching on, and flash again. Make a backup first; the
install steps show how. Never change the **Option bytes** in
STM32CubeProgrammer.

On the F V2, DipStick goes in through the unit's own update drive, which stays
in place, and you go back to the stock firmware the same way.

Like any third-party firmware, you install it at your own risk.

## Can I install from my browser instead?

Yes, at [nanovna-dipstick.com](https://nanovna-dipstick.com), made by
RaveOfTheWaves of the DipStick team and still in beta. It runs in Chrome or
Edge on a computer.

- **H4 and 2.8" H:** it saves a backup of the unit, calibrations included, to
  your computer first. It checks each file before writing it, and reads the
  unit back afterwards to make sure the write is right. On Windows the browser
  needs the same WinUSB driver as the kit: see the Zadig steps.
- **F V2:** it gives you `update.bin` and walks you through copying it to the
  unit's update drive.

Problems with the site itself go to RaveOfTheWaves's installer project, linked
at the bottom of the site.

## The H4 file is a .dfu now. Where is the .bin?

From DT-2.0 the H4 firmware is in two parts, with the stock firmware's factory
calibration left untouched between them. Only a `.dfu` or a `.hex` can carry
that, so there is no `.bin`: a `.bin` of both parts would write zeros over the
factory calibration. The Windows kit installs the `.dfu` for you. With
dfu-util it is `dfu-util -a 0 -D` and the name of the `.dfu` file, then switch
off and on. An update from DT-1.x keeps your calibrations, saved results and
settings. If the second part is missing, the H4 says so on its screen and goes
to update mode: install the `.dfu` again. The 2.8" H and the F V2 still use a
`.bin`.

## How do I go back to the stock firmware?

Flash the backup you made before installing, the same way you flashed
DipStick. No backup? On the H4 or H, use the file for your model from
[NanoVNA-D releases](https://github.com/DiSlord/NanoVNA-D/releases). For the
F V2, see [its README](NANOVNA_F_V2/README.md).

## Will I lose my calibrations when I install or update?

No, as long as you don't tick "Full chip erase" in STM32CubeProgrammer. On an H4 coming from the stock firmware, DipStick imports the calibrations saved there if that firmware keeps them where NanoVNA-D does, as stock 1.2.50 does. Older stock firmware keeps them elsewhere (1.1.01 does): nothing is imported from it, so calibrate each range you use after installing. Calibrations you make in DipStick stay through updates.

## Do I have to calibrate before I can use it?

On the H4 you can measure straight away: any range without a calibration of
your own gets a built-in starter. Starters are rough, so for readings you can
trust, calibrate each range you use with your own kit (about a minute). On the
2.8" H and the F V2 there are no starters: calibrate first.

## Are calibrations kept on the SD card?

No. They are kept in the unit's own memory. On an H4 with an SD slot (hardware
4.3 and later), **Settings → Back up to SD** puts a spare copy on the card, and
**Restore from SD** brings it back.

## My band is not in the lists (4m, 8m, ADS-B, PMR446). How do I measure it?

On the H4, from DT-2.0, with a **Custom range**: a band of your own. In
Antenna Check press BAND and open the fifth row, Custom range. Type a Start and
an End, then select Use this range. Or tap the boxed TARGET value in Antenna
Check and type any frequency: if no band has it, DipStick makes a custom range
5% either side of it. Antenna Check, the charts and Tune Mode all run on it.

It needs a calibration that covers it. The easy way is **Calibrate →
Everything**, once: one rough calibration over 1.5 to 1000 MHz, used only where
no other calibration reaches. For the best readings on a range you use a lot,
calibrate This band only with the range on screen.

The H4's band list itself stays as it is. 4m is a custom range of 70 to 72 MHz
(or your country's edges), and 970 to 1100 MHz covers ADS-B 978 and 1090.
DT-1.17 and earlier do not have the Custom range. On the 2.8" H it comes with
Lite 0.18, which is still in testing. The F V2 has ADS-B 978 and 1090 as bands
and no custom range yet.


## It says NO CAL or NOT CALIBRATED HERE, and the number is gray

Nothing is calibrated for that band or frequency. From DT-2.0 the H4 still
shows a number there, in gray and with no GOOD, OK or HIGH, because an
uncorrected reading can look fine on a dummy load and mean nothing. In Antenna
Check press CAL and calibrate. In Tune Mode, NOT CALIBRATED HERE means no
calibration covers the frequency you tuned to: move to a frequency that is
covered, or calibrate a range that covers it. Calibrating Everything once
fills the gaps between the ranges.

## My H4 says 128 KB in STM32CubeProgrammer. Can I use it?

Use `dfu-util` instead of STM32CubeProgrammer, which refuses to write the
file. These units normally work, but one has been reported to lose its
calibrations at power-off ([issue #34](../../issues/34)). See *128 KB units*
in the [README](README.md#128-kb-units).

## My 2.8" NanoVNA-H says 64 KB in STM32CubeProgrammer. Can I use DipStick Lite?

Several owners have, with `dfu-util` instead of STM32CubeProgrammer
([issue #89](../../issues/89)). These units report 64 KB but are written and
run beyond it: the firmware they ship with is already larger than 64 KB.
Make a backup first, then install with `dfu-util`. The
[step-by-step guide](INSTALL-Lite.md) walks through it, including getting
dfu-util on Windows. Reported working on hardware 3.6_MS and on a unit sold as V3.7.
If yours loses its calibrations at power-off afterwards, please say so on the
issue.

## Zadig fails with "Error 0x800b0109" on Windows

Windows refused the certificate Zadig makes to sign the driver it installs, so
this happens before DipStick or the NanoVNA are involved. One owner got past it
in Device Manager: with the unit in update mode, right-click it, choose *Update
driver*, *Browse my computer for drivers*, *Let me pick*, and pick the
**STM32 BOOTLOADER** driver that is already on the computer
([issue #208](../../issues/208)). Running Zadig as administrator did not help
there. On a work or school computer, policy can block drivers like this
altogether; then use another computer. Linux, a Mac or a Raspberry Pi need no
driver at all.

## The Windows kit sits at "Don't unplug the H" and never finishes

An install usually takes well under a minute. If the kit is still on "Don't
unplug the H" after a few minutes, the write has stopped partway. (The H4 kit
from DT-2.0 on does not wait for ever: it ends the step after a few minutes
and says what to do, which is the same as below.) The unit is
not damaged: its update mode is built into the chip, so an install that did not
finish can always be done again.

1. Unplug the unit, put it back in update mode, and run `install.bat` again
   from the unzipped folder, with a short cable you know carries data.
2. If it stops again, plug the unit in through a USB hub. On some newer
   computers the unit is found, but the transfer then stops partway. ST, which
   makes the unit's processor, lists this as a known problem with the
   processor's update mode, and a hub between the computer and the unit is its
   fix.
3. Or install from your browser at
   [nanovna-dipstick.com](https://nanovna-dipstick.com), made by RaveOfTheWaves
   of the DipStick team and still in beta. It backs up the unit first, then
   installs the same release files. It runs in Chrome or Edge and needs the
   same driver as the kit.
4. The [web installer by VU22DX](https://ds.vu22dx.com/) works too. It is not
   part of this project, but it installs the same release files. It retries a
   step the unit misses, and it has installed DipStick where the kit stalled
   ([issue #293](../../issues/293)).

## What is the Generator chip setting, and which one do I pick?

It tells DipStick which oscillator chip your unit has, so it knows how to make
the frequencies above a few hundred MHz. It is the same setting as MODE under
EXPERT SETTINGS in the stock NanoVNA-D firmware. The label on the back tells you
which to pick:

| Back label | Setting |
|---|---|
| 4.3_MS, 4.4_MS, 3.6_MS | MS5351 |
| 4.4_ZK | SWC5351 |
| No suffix (older units) | Si5351 |

If you change it, calibrate again. On the one H4 tested (4.3_MS), all three
settings calibrated and measured correctly, so a wrong choice is not always
visible. Match the label anyway: it is what the firmware was designed around.

## I put the wrong part on during calibration and it did not warn me

It warns one step later than you might expect. The OPEN step cannot be judged
alone, so a wrong part there is reported after you measure the SHORT, as "OPEN
read like a LOAD", with a REDO OPEN key. A wrong part at the SHORT or LOAD step
is reported at that step. From DT-1.13 on the H4 and Lite 0.12 on the H this
holds on all three ranges; before that, the 800 to 1000 MHz range could miss it.

Screw each part fully home before you measure. A part that is only resting on
the connector reads like an open, and that looks like a wrong part.

## Antenna Check says "NO DIP" (or "dummy load") on my antenna

That message means the SWR barely changes across the sweep. For broadband
antennas that use a lossy matching unit to stay low on every band, such as the
Comet CHA-250B, that is the true picture: they are built to look like that. On a
tuned antenna (a coil-loaded whip, a screwdriver, a hamstick) it is not normal
and points to a calibration done with something connected, or very lossy coax.
Quick check: with nothing connected the same setup should read a very high SWR,
and with the 50 ohm load about 1.0.

From DT-2.0 on the H4 there is a second NO DIP line, "Best SWR is 10 or more:
no match here." That one is not a flat curve: the antenna matches nowhere in
the sweep, so there is no trim advice to give. Check that it is the right band,
then the antenna and the feed line.

## Taps land in the wrong place, or a key answers when I press beside it

Run the touch calibration again, and use the stylus or a fingernail for it,
not a fingertip. These screens sense pressure, and a fingertip presses a wide
patch, so the unit records a point that is a little off and every tap after
that is off by the same amount. On the H4 and the F V2 it is under Settings,
Touch calibration. On the 2.8" H it is Settings, Touch cal. On the H4 and the
H the calibration screen is drawn sideways: tap each cross where it is drawn.

## Does NanoVNA-Saver still work?

Yes, over USB, as with the stock firmware. On the H4, builds before DT-1.10
froze when a PC program asked for a sweep: update if yours does. On the F V2
there is no USB connection to PC programs yet.

## Can it measure my radio's power, or field strength?

No. A NanoVNA measures antennas and cables by sending out its own small
signal. Never connect a transmitter to it: that can damage it. For power you
need an RF power meter, or a tinySA with enough attenuation in line.

## What are Loss / Gain, Filter Check and Choke Check?

The PORT 2 screens, new on the H4 in DT-2.0, under **Advanced**. They measure
what gets from PORT 1 to PORT 2:

- **Loss / Gain**: how many dB a cable, an attenuator, a switch or a small
  preamp loses or adds, as a curve with a marker.
- **Filter Check**: what kind of filter it is, what your band loses in it and
  where it passes.
- **Choke Check**: how many dB a common-mode choke blocks on each HF band and
  on 6m and 2m, with green, yellow or red for good, okay or not effective. On
  6m and 2m the test leads matter: MEASURE on those rows reads them first, in
  two steps, and takes them out.

They need a calibration with the THRU step: after OPEN, SHORT and LOAD, join
PORT 1 to PORT 2 with your cables and press MEASURE. A PORT 2 screen that
finds it missing offers a THRU key. Readings past about 60 dB of loss are
shown as "at least 60 dB", which is as far as the H4 can tell. These screens
are for small signals: never connect a radio's or an amplifier's output to
either port. The 2.8" H does not have the room for them.

## Is there a Smith chart on the 2.8" H? Why "Lite"?

The H's chip has about a third of the H4's room, so Lite cannot hold
everything at once. The H4 version has the Smith chart, Multi-band Scan,
themes, help pages and SD backup. Lite keeps the antenna and cable tools.

Lite comes as two files, and you install one or the other:

| File | Smith chart | SD card support |
|---|---|---|
| `NanoVNA-H_DipStick-Lite-x.y.bin` | No | Yes |
| `NanoVNA-H_DipStick-Lite-x.y-smith.bin` | Yes | No |

The Smith file makes room by leaving out SD card support, which Lite's screens
never used. What you lose is the `sd_list`, `sd_read` and `sd_delete` console
commands and running a `config.ini` from a card at power-on. If your H has a
card slot, take the card out for the Smith file. Both are DipStick Lite, and
you can swap between them without losing calibrations. Before Lite 0.15 the
Smith file had "experimental" in its name.

## What is "PC link" in Lite's Settings?

It chooses how a PC program such as NanoVNA-Saver or VNA Air reaches the H:
**USB** (the default, and what you want with a USB cable) or **Serial** (the
UART pins on the board, for add-ons). Leave it on USB unless you know you need
the other. The H4 has no such setting.

## My F V2 is a Rev.C or a Rev.D. How do I tell, and does it matter?

It matters: the two boards have different processors and need different
files. Before installing, open the **stock** firmware's About screen and read
the Hardware line: it says `Rev.C` or `Rev.D`. Rev.D takes
`NanoVNA-FV2_DipStick-Vx.y.bin`; Rev.C takes
`NanoVNA-FV2-RevC_DipStick-Vx.y.bin`. The Rev.D file on a Rev.C board stops at
`Running APP...`. If you get that, go back to stock the usual way and use the
other file.

On a Rev.C, going from stock to DipStick (or back) loses the touch calibration
and the calibrations, so redo them once. Updating DipStick keeps them. The
Rev.C build is by olibob and has been tested on one unit.

## My F V2 screen is blank or scrambled after installing

F V2 units are built with several different screens. Switch on holding the
middle key: the top line of the update screen ends in `LCD:` and six digits.
DipStick was written and tested on `LCD:004000`. From V0.12 it carries the
settings for the other screens too. `LCD:008000` has since worked on a Rev.C
unit and on an F V3; the rest are untested on real units. Go back to the
stock firmware and tell us the six digits in
[Issues](../../issues).

## Does the F V2 build change anything that stays after I go back to stock?

DipStick keeps its settings and calibrations in a part of the memory the stock
firmware does not use, and does not write to the part where the stock firmware
keeps its own. It installs as `update.bin` through the unit's own updater, and
going back to stock is the same step with the stock file.

## Some builds say "experimental". What does that mean?

It means the build has passed the automatic tests and the PC simulator, but
has not yet been run on that hardware by us. The changelog and each release
page say which build was last tested on a real unit. If you try one, a short
"works on my unit" in Issues helps as much as a bug report.

## Where are the 3D printed stands from the video?

Coming. They will be posted when they are ready.

## Someone posted a command that is supposed to fix my problem. Should I run it?

Not without checking it first. Never run a command from a comment, here or on
YouTube, unless the same command is in this project's README, an install guide
or a release's notes. A fix from this project is a file on the
[Releases](../../releases) page or a step in those documents. It is not a line
to paste into PowerShell or a terminal that downloads and runs something from
another website. A command like that can install malware on your PC, however
helpful the comment sounds and however well it describes your problem. If you
are not sure, ask in the issue before you run anything. If you see a comment
like that, please report it.

## I found a bug, or I have an idea

Please open an [issue](../../issues), not a YouTube comment: it stays in one
place and nothing gets lost. The bug form asks for your model, DipStick
version and hardware version. Leave out personal details such as addresses
and serial numbers.

## Can I help?

Yes. Testing pre-releases on your unit is the most useful thing, above all on
hardware we don't own. [RELEASING.md](RELEASING.md) has the checks and how to
report them, including when everything works. Code is welcome too: see
[CONTRIBUTING.md](CONTRIBUTING.md).
