# Testing and releasing

How a test build becomes a release, and how to say that one works. A report
that everything passed counts as much as a bug report: without one, nobody
knows whether the build was fine or simply never tried.

## The steps

1. **Test build.** The maintainer publishes it as a pre-release, for example
   `lite-0.17-test1`, and opens one **Release test** issue for that version.
   The release notes link to the issue and say whether the build has run on a
   real unit yet.
2. **Testing.** Anyone with the hardware runs the checks in that issue, or just
   some of them, and replies there with a short report.
3. **Ticking off.** The maintainer links each report next to the lines it
   passed, and ticks a line once enough units have passed it (see below).
4. **Release.** When the list is done (see below), the version is released and
   the issue is closed.

Each version has one issue. If test 2 follows test 1, the same issue carries on.

## Reporting a test

Reply in the version's Release test issue. Copy this and fill it in:

```
File: (full name of the file you installed)
Hardware version: (back label, for example 3.6_MS; on an F V2 the board, Rev.C or Rev.D)
Updated from: (for example Lite 0.15, or stock)
Installed with: (the Windows kit, the browser installer at nanovna-dipstick.com, dfu-util, or other)

1 Starts every time: pass / fail / not tested
2 Calibration: pass / fail / not tested
(and so on, using the numbers in the issue)

Notes: (anything odd, even if it passed)
```

- **You don't have to do every check.** Put "not tested" for the rest.
- **"All pass" is a fine report**, as long as it names the file and the
  hardware version.
- **If something fails, say so there**, then open a bug report if it needs more
  than a line or two, and link it.
- Leave out serial numbers and other personal details.

Please don't open a new issue just to say a build works.

## When a version is ready

- **A version that only fixes things:** one unit has passed every line, with a
  link to its report. Reports keep being collected on the release itself, and
  a quick follow-up version comes out if something turns up.
- **A version that changes how the firmware is installed or where things are
  stored** (DT-2.0 is one, and so is any change to an install kit): **two
  different units** have passed every line, with a link to each report.
- Only real units count, not the simulator.
- If the release has more than one file, the units can be spread across
  them, but at least one has run each file through the checks listed for it.
- No failure is still open that the maintainer considers blocking.
- The release is built from the same source as the last test build.

**Skipping a line.** Sometimes too few people have the hardware or the cable.
The maintainer can skip a line, or accept fewer units, by writing "Skipped:" or
"Accepted on one unit:" and the reason next to it. The release notes then say
so, for example under "Not run on a unit in this version".

**After a new test build.** Untick only the lines the new changes could affect,
and say which ones in a comment. Earlier passes still count for the rest.

**Ports without enough testers** can stay pre-releases for as long as needed.

## For the maintainer

- [ ] Publish the test build as a pre-release, with the SHA-256 of each file
- [ ] Ask RaveOfTheWaves whether the browser installer at nanovna-dipstick.com
      can install the new files, and say in the notes whether it can
- [ ] Open a Release test issue from the template and add a line for each change
- [ ] Link the issue from the release notes
- [ ] Link each report next to the lines it passed, and tick a line once enough units have passed it
- [ ] When the list is done, tag and publish the release
- [ ] Name the testers in the release notes, and list any skipped lines
- [ ] Update "Current version" and the "Start here" table in the README, and
      close the issue
