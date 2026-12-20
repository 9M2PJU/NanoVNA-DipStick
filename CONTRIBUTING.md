# Contributing to DipStick

Thanks for helping! Bug reports, testing on different units, docs fixes and code
are all welcome. Every contribution is credited in the changelog, the release
notes and the README.

## Reporting a bug

Use the **Bug report** form under Issues. The most useful details:

- which NanoVNA it is: the 4" H4, the 2.8" H (DipStick Lite) or the F V2
- the DipStick version (the About screen)
- the hardware version from the back label (for example 4.3_MS, 4.4_ZK)
- on an F V2: the screen ID, the six digits after `LCD:` on the update screen
- for flashing problems: the NVM size STM32CubeProgrammer shows, and the log
- a photo of the screen

Please keep personal details (addresses, phone numbers, serial numbers) out of
issues: they are public.

## Testing a build

Many of the builds are tested by the people who own the hardware. If you try a
pre-release, reply in its **Release test** issue, which the release notes link
to. "All pass" with the file name and your hardware version is as useful as a
bug report. The checks, a form to copy, and what a version needs before it is
released are in [RELEASING.md](RELEASING.md).

**Before you start**

- Use the same unit, the same test load and the same calibration for the build
  and for main, and check the calibration first (HF, VHF/UHF, LoRa and ADS-B
  are calibrated separately). A 100 ohm resistor on an SMA plug is a cheap,
  good load. State the load and the figure you got on main next to the build
  under test.
- Read the screen first, then send at most one USB command, then read again.
  Never send USB commands while someone is reading a screen. Say whether any
  USB command was sent before a reading.

**USB commands and Tune / Antenna Check (NanoVNA-H)**

After a USB shell `scan` (or `capture` and similar), Tune and Antenna Check can
keep changing frequency while SWR and impedance stay frozen (issue 174). Send
`resume` once over USB to clear it, or power cycle. Read those screens after a
clean power cycle, before any USB command, and say so if you saw a difference
after USB commands.

**Flashing the 2.8" H (DipStick Lite)**

Check the file's sha256 against the release or CI artifact, send `reset dfu`
over USB (or hold the DFU key combination), then:

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D <image>.bin
```

Calibration and settings normally survive, but check your calibration
afterwards. If you plan to read Tune, don't send USB commands straight after
flashing.

**What to put in a report**

```
Image: <file> (<bytes>, sha256 <first 8 characters>); unit: <H or H4, hardware
version>; load and main reading: <...>; checked: <list>; not checked: <list>.
```

## Sending code

1. Fork the repository and make a branch.
2. Build (needs `arm-none-eabi-gcc`, tested with 13.2): `make TARGET=F303` for
   the H4, `make TARGET=F072` for DipStick Lite on the 2.8" H, or
   `make -C NANOVNA_F_V2` for the F V2 (add `REVC=1` for Rev.C boards).
3. Test on a PC with the simulator. It runs the real DipStick code against a
   simulated antenna, calibration parts, jog, touch and screen:
   ```
   cd tools/sim
   gcc -O1 -w -I../.. -I../../vna_modules -o dt_sim dt_sim.c \
       ../../vna_modules/dt_screens.c ../../vna_modules/dt_gfx.c ../../vna_modules/dt_fonts.c -lm
   mkdir -p out && ./dt_sim
   ```
   It must end with `ALL PASSED`. Screenshots of every screen land in `out/`.
   The simulator does not exercise the USB shell, so a change that touches
   `scan`, `capture`, `reset` or sweep control needs a run on a unit.
   DipStick Lite has its own: `gcc -O1 -w -o dtl_sim dtl_sim.c -lm`, then
   `mkdir -p out_lite && ./dtl_sim`. The exact commands for every build,
   with the sanitizers CI uses, are in `.github/workflows/ci.yml`.
4. Add a simulator test for anything new (see how the existing ones in
   `tools/sim/dt_sim.c` drive the jog, keys and touch).
5. Open a pull request. GitHub builds it and runs the tests automatically, and
   reports the firmware size and RAM use. Say which unit you tried it on, or
   that it has only run in the simulator.

**One change per pull request.** A bug fix, a new screen and a refactor are
three pull requests. Small ones are reviewed and merged within days; a large
mixed one has to wait until every part of it can be checked.

## Bringing a port to another analyzer

Ports to other analyzers are welcome here. You are just as free to publish
yours on its own: the GPL allows both, as long as the credits and the source
go with it.

Why bringing it here can help:

- **More testers.** Owners of your model find its test files on the same
  releases page as everyone else's, and report in one issue.
- **Help with bugs.** Fixes to the shared screens and the analyzer reach your
  build too, and other contributors can look into problems with you.
- **One place to look.** Users do not have to work out which copy is newest.
- **You keep the credit.** You are named as the port's maintainer in its
  README, in the main README and in its release notes.

How it goes:

1. Say what you are working on in the model's issue (open one if there is
   none), then open a pull request.
2. Keep the port in its own folder. Changes to shared files should be small
   and take effect only in your build: every other model's files must come out
   byte for byte the same.
3. Say who maintains it, and which units it has run on.
4. Once it builds here and has run on a real unit, it goes out as a test file
   (a pre-release), as [RELEASING.md](RELEASING.md) describes, and it stays
   experimental until owners have run the checks.

## House rules

DipStick was made to be easy, not to do everything. A NanoVNA can do far more
than DipStick shows, and for all of it the stock NanoVNA-D firmware is the one
to run: switching back is always possible. These rules keep DipStick what it
set out to be. They are about the project's direction, not about anyone's
work.

- **DipStick Lite is finished for now. Bug fixes will occur.** Lite cannot
  hold everything, and it is not meant to. Features for the full DipStick
  (the H4 and the units that share its screens) are still welcome.
- **Want a Lite with something extra?** Build it in your own repository, give
  it its own name, keep the license and the credits, and tell us: the README
  links to community builds. Its questions and bugs then go to your page.
  The options Lite already has (the Smith chart build, the SD card) stay.
- **A change is for something.** Say what it lets a user do, or which fault it
  fixes. A change that frees memory or reworks code with nothing waiting for
  it is kept in mind, not merged: every change has to be tested on real
  units, and that time is scarce.
- **No new build options for optional features.** Each one is another
  version of the firmware that somebody has to build, test and support, and
  nobody owns a unit for every combination. A change that is worth having is
  on for everyone. Options that pick a board (`REVC=1`, `V3=1`, `SCREEN=28`)
  are a different thing and are fine.
- **A feature has to explain itself on the screen.** If a key needs a
  paragraph in the manual before it can be used, it is not ready. (The JIG key
  of DT-2.0 worked, and was folded into MEASURE in DT-2.01 for this reason.)
- **Space is tight.** On the H4 the firmware has room to grow before the
  calibration area, but fixed RAM must stay under **32 KB**: that is all an H4
  whose chip reports 128 KB is guaranteed, and the build stops if it goes over.
  DipStick Lite has about 3 KB of flash left on the H, so a new Lite feature
  usually has to free the space it uses.
- **Keep the screens simple.** DipStick answers "is my antenna (or cable)
  good, and what do I change?" Features that help with that fit best.
- **One feature, every model that can hold it.** The H4, the F V2 and the
  F V3 share their screens (`vna_modules/dt_ui.c` and `dt_screens.c`), so a
  feature written for the H4 should also work on the F V2: build both and run
  both simulators. DipStick Lite has its own screens and very little room, so
  a feature goes there only if it fits. Fixes go to every model they apply
  to. If something cannot go to a model, say why in the pull request. One
  example: the call sign line is F V2 only, because the H4's RAM is nearly
  full.
- **Don't break saved data.** Calibrations, settings and saved results must
  survive an update. If you need a setting, look at how existing ones are
  stored in `config._reserved` before adding one.
- **No personal information or local paths** in code, comments or commits.
- Text on screen: short, plain English, no jargon where a plain word works.

## License

DipStick is GPL v3 or later, like NanoVNA-D. By sending a pull request you
agree to license your contribution the same way.
