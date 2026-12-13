---
name: Release test (maintainer)
about: The checklist for one test build. To report a result, reply in the version's existing issue instead.
title: "Release test: "
labels: help wanted
---

**Version:** <!-- for example Lite 0.17 -->
**Current test build:** <!-- link to the pre-release -->
**Run on a real unit yet?** <!-- no / yes, which -->

Have this unit? Run any of these checks and reply with a short report. "All pass" is useful too. [How to report, with a form to copy](https://github.com/HamRadioDude/NanoVNA-DipStick/blob/main/RELEASING.md#reporting-a-test).

## Each file

<!-- Copy this block for each file in the release. -->

**File:** `name.bin`

- [ ] **1. Starts every time.** Switch off and on five times.
- [ ] **2. Calibration.** Calibrate each range with the correct parts. No warning appears, and it is still there after switching off and on.
- [ ] **3. Antenna Check.** With the 50 ohm LOAD on, SWR reads close to 1.0. With nothing connected, it reads HIGH.
- [ ] **4. Every screen opens.** Switch off and on, then open each entry of the main menu once. None freezes the unit.
- [ ] **5. On its own.** With the USB cable unplugged: five minutes in Antenna Check, then two in Cable Check. No freeze.
- [ ] **6. Quick off and on.** Switch off and straight back on, three times. Each time the unit starts, and with the LOAD on, the highest band you use reads a steady 1.0. If it does not, say whether the previous release does the same.

## Once per version, on any file

- [ ] **7. Updating.** Calibrations and settings made on the previous release are still there after the update.
- [ ] **8. Keys and touch.** Taps land where they should, the jog works, and MENU or BACK gets you out of every screen.
- [ ] **9. Cable Check.** A cable of known length, far end open, reads about right.
- [ ] **10. USB.** The unit answers a PC program, and comes back after `reset`.

## New in this version

<!-- One line per change that can be seen on a unit, with the issue or pull request. Number them on from 11. -->

- [ ] **11.**

---

<!-- Maintainer: link each report next to the lines it passed, and tick a line when two different units have passed it. To skip one, write "Skipped:" and why. After a new test build, untick the lines it could affect. -->
