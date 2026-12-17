#!/usr/bin/env python3
"""Run every emulator check on one firmware image and say whether it passed.

Usage: check.py binary.bin binary.elf [--update | --no-screens]

For the SAA-2N (V2_2) image:
  - screens: a fixed walk through the menus, Settings, About, Advanced,
    Calibrate and Antenna Check (with a made-up calibration and antenna),
    compared pixel for pixel with the fingerprints in golden-saa2n.txt;
  - sweeps (DT-1.17 and later): after a band change no sweep counts as
    fresh, a leftover sweep shows nothing, a fresh one is analysed;
  - start-up keys (emu_boot.py), the V2 bootloader (emu_bootloader.py, only
    where the repository keeps bootloader/binary.bin) and touch calibration
    (emu_touchcal.py).
For the Plus4 image: start-up keys, touch calibration, and a calibration and
Antenna Check through the real main loop with a stand-in for NanoRFE's
measurement code (emu_plus4.py), compared with golden-plus4.txt.

--no-screens skips the pixel comparison and keeps the rest: for automatic
builds where the screens are expected to change, so no reference has to be
kept up to date. --update records the current screens as the new fingerprints: use it only
after a change that is meant to change what is drawn, and look at the PNGs
first. Exits 1 if anything failed. Needs: unicorn, pillow, pyelftools, and
arm-none-eabi-nm on the PATH.
GPL v3 or later.
"""
import hashlib, os, re, subprocess, sys, tempfile
from PIL import Image
import elfinfo

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

# The SAA-2N walk. TAP touches a text where the firmware drew it, so the walk
# works on any panel size; EXPECT stops it as soon as it is on the wrong screen
# (#3 = the calibration step, which has no title). CAL puts a saved HF ALL
# calibration in place, SWEEP a sweep of an antenna dipping at 14.2 MHz.
# FRESH marks the previous range's sweep as finished just before the band
# change, so the change itself has to clear the flag (otherwise it reads 0
# whether or not the firmware guards against a leftover sweep).
SAA2N_SCRIPT = ','.join([
    'EXPECT:MAIN MENU', 'SHOT:menu',
    'TAP:Settings', 'EXPECT:SETTINGS', 'SHOT:settings',
    'TAP:About', 'EXPECT:ABOUT', 'SHOT:about', 'LONG', 'LONG', 'EXPECT:MAIN MENU',
    'TAP:Advanced', 'EXPECT:ADVANCED', 'SHOT:advanced', 'LONG', 'EXPECT:MAIN MENU',
    'TAP:Calibrate', 'EXPECT:CALIBRATE', 'SHOT:calibrate', 'C', 'EXPECT:#3', 'SHOT:cal_step1',
    'LONG', 'LONG', 'EXPECT:MAIN MENU',
    'CAL', 'TAP:Antenna Check', 'EXPECT:BANDS', 'SHOT:bands', 'C', 'EXPECT:HF', 'SHOT:hf_bands',
    'R', 'R', 'R', 'R', 'R', 'FRESH', 'C', 'EXPECT:ANTENNA CHECK', 'FLAG', 'SHOT:band_picked',
    'STALE', 'SHOT:leftover_sweep', 'FLAG', 'SWEEP', 'SHOT:fresh_sweep',
])
PLUS4_SCRIPT = ('WAIT:300,SHOT:menu,C,WAIT:200,SHOT:calibrate,C,WAIT:200,SHOT:cal_step1,'
                'C,WAIT:3000,C,WAIT:3000,C,WAIT:3000,SHOT:calibrated,C,WAIT:2000,SHOT:antenna_check')

results = []
def result(name, ok, detail=''):
    results.append((name, ok, detail))
    print(f"{'ok  ' if ok else 'FAIL'} {name}{': ' + detail if detail else ''}", flush=True)

def run(script, *args, timeout=1800):
    p = subprocess.run([sys.executable, os.path.join(HERE, script), *args],
                       capture_output=True, text=True, timeout=timeout)
    return p.returncode, p.stdout + p.stderr

def fingerprints(outdir):
    """name -> sha256 of the picture's pixels (not of the PNG file, which can vary)."""
    fp = {}
    for f in sorted(os.listdir(outdir)):
        if f.endswith('.png'):
            im = Image.open(os.path.join(outdir, f)).convert('RGB')
            fp[f[:-4]] = hashlib.sha256(f'{im.size}'.encode() + im.tobytes()).hexdigest()[:16]
    return fp

def compare(golden, fp, update, outdir):
    path = os.path.join(HERE, golden)
    if update:
        failed = [n for n, ok, _ in results if not ok]
        if failed or not fp:
            result('screens not recorded', False, f"a check failed ({', '.join(failed)})" if failed else 'no screens were taken')
            return
        with open(path, 'w') as f:
            f.write(f'# Screen fingerprints for {golden[7:-4]} (tools/emu/check.py --update)\n')
            for k, v in fp.items():
                f.write(f'{k} {v}\n')
        result('screens recorded', True, f'{len(fp)} in tools/emu/{golden}')
        return
    if not os.path.exists(path):
        result('screens', False, f'no tools/emu/{golden} yet: run with --update once')
        return
    want = dict(l.split() for l in open(path) if l.strip() and not l.startswith('#'))
    bad = [k for k in sorted(set(want) | set(fp)) if want.get(k) != fp.get(k)]
    result('screens', not bad, f'{len(fp)} match tools/emu/{golden}' if not bad else
           f"differ: {', '.join(bad)} (pictures in {outdir})")

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    update = '--update' in sys.argv
    screens = '--no-screens' not in sys.argv
    if len(args) != 2:
        sys.exit(__doc__)
    img, elf = (os.path.abspath(a) for a in args)
    syms = elfinfo.symbols(elf)
    plus4 = syms['vector_table'] == 0x08008000
    out = tempfile.mkdtemp(prefix='emu-check-')
    print(f"{'Plus4' if plus4 else 'SAA-2N'} image {os.path.basename(img)}; pictures in {out}")

    # start-up keys: none starts the firmware, center and right ask for the bootloader
    for key in ('none', 'center', 'right'):
        code, o = run('emu_boot.py', img, elf, key)
        if key == 'none':
            ok = 'reached=board::boardInit()' in o and 'error=None' in o
        else:
            ok = 'magic=0xdeadbabe' in o and 'AIRCR=0x5fa0004' in o and 'error=None' in o
        result(f'start-up, jog {key}', code == 0 and ok, '' if ok else o.strip()[-300:])

    code, o = run('emu_touchcal.py', img, elf)
    result('touch calibration', code == 0, '' if code == 0 else o.strip()[-300:])

    if plus4 and not os.path.exists(os.path.join(HERE, 'emu_plus4.py')):
        result('Plus4 main loop', False, 'emu_plus4.py is not in this copy of the emulator')
    elif plus4:
        code, o = run('emu_plus4.py', img, elf, out, PLUS4_SCRIPT)
        m = re.search(r'returned early: (\d+)', o)
        result('Plus4 main loop', code == 0 and o.rstrip().endswith('ok') and m and m.group(1) == '0',
               '' if m and m.group(1) == '0' else o.strip()[-300:])
        if screens: compare('golden-plus4.txt', fingerprints(out), update, out)
    else:
        # The stock bootloader's image is only in a repository that keeps one
        boot = os.path.join(ROOT, 'bootloader', 'binary.bin')
        if os.path.exists(boot) and os.path.exists(os.path.join(HERE, 'emu_bootloader.py')):
            code, o = run('emu_bootloader.py', boot, img)
            ok = ('magic=no  left=up   -> JUMPED' in o and o.count('stayed in BOOTLOADER') == 3)
            result('bootloader', code == 0 and ok, '' if ok else o.strip()[-300:])
        else:
            print('skip bootloader: no bootloader/binary.bin here', flush=True)

        code, o = run('emu_dt.py', img, elf, out, SAA2N_SCRIPT)
        m = re.search(r'^panel (\d+x\d+)', o, re.M)
        ok = code == 0 and o.rstrip().endswith('ok')
        result('screen walk', ok, (f'panel {m.group(1)}' if m else '') if ok else o.strip()[-300:])
        if code == 0:
            if 'dt_sweep_fresh' in syms:
                flags = re.findall(r'dt_sweep_fresh = (\d)', o)
                fp = fingerprints(out)
                ok = (flags == ['0', '0'] and fp.get('leftover_sweep') == fp.get('band_picked')   # nothing shown
                      and fp.get('fresh_sweep') != fp.get('leftover_sweep'))                  # analysed
                result('sweeps after a band change', ok, '' if ok else f'flags {flags}')
            if screens: compare('golden-saa2n.txt', fingerprints(out), update, out)

    failed = [n for n, ok, _ in results if not ok]
    print('ALL PASSED' if not failed else f"FAILED: {', '.join(failed)}")
    sys.exit(1 if failed else 0)

main()
