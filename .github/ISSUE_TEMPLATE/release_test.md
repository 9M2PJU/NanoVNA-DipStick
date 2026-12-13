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

## Once per version, on any file

- [ ] **4. Updating.** Calibrations and settings made on the previous release are still there after the update.
- [ ] **5. Keys and touch.** Taps land where they should, the jog works, and MENU or BACK gets you out of every screen.
- [ ] **6. Cable Check.** A cable of known length, far end open, reads about right.
- [ ] **7. USB.** The unit answers a PC program, and comes back after `reset`.

## New in this version

<!-- One line per change that can be seen on a unit, with the issue or pull request. Number them on from 8. -->

- [ ] **8.**

---

<!-- Maintainer: link each report next to the lines it passed, and tick a line when three different units have passed it. To skip one, write "Skipped:" and why. After a new test build, untick the lines it could affect. -->
