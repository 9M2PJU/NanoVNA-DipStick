# Firmware emulator

Runs the built firmware (`.bin` + `.elf`) on a PC in
[Unicorn](https://www.unicorn-engine.org/), host layer and all, with no unit needed. The
simulator in `tools/sim` has its own host layer, so this is what catches problems in
`dt/dt_host.cpp` and `main2.cpp`.

    python3 -m venv emu && emu/bin/pip install -r NANOVNA_V2/tools/emu/requirements.txt
    emu/bin/python NANOVNA_V2/tools/emu/check.py NANOVNA_V2/build/<file>.bin NANOVNA_V2/build/<file>.elf --no-screens

It also needs `arm-none-eabi-nm` on the PATH. `check.py` takes about 45 seconds and checks:

- start-up, and the jog keys that ask for the bootloader (`emu_boot.py`);
- touch calibration against simulated panels (`emu_touchcal.py`);
- a walk through the menus, Settings, About, Advanced, Calibrate and Antenna Check, with a
  made-up calibration and antenna (`emu_dt.py`). Taps find menu items by their text, so it
  works at any panel size;
- after a band change, that a leftover sweep of the old band is never analysed, and a fresh
  one is.

The V2 job runs it with `--no-screens`. Without that option it also compares every screen
pixel for pixel with fingerprints in a `golden-saa2n.txt` (`--update` records them), which
would have to be re-recorded after every change to the shared screens.

These files are copies from
[ukbodypilot/NanoVNA-V2-DipStick](https://github.com/ukbodypilot/NanoVNA-V2-DipStick/tree/main/tools/emu),
where they are developed, together with a bootloader check and Plus4 support that aren't needed
here. [Its BUILDING.md](https://github.com/ukbodypilot/NanoVNA-V2-DipStick/blob/main/doc/BUILDING.md#the-emulator)
describes each script's options. GPL v3 or later.
