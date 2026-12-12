#!/usr/bin/env python3
"""Check the Lite build's printf calls pass floats through ARG_F().

On Lite, chprintf reads %f arguments as raw float32 bits (a uint32_t) to avoid
float->double conversions. A %f argument that is not wrapped in ARG_F() prints
garbage on the H and works fine in the simulators, so nothing else catches it.
%q and %F are compiled out of chprintf on Lite and must not be used.

Runs the real compiler flags (from `make -n`) with -E, so only code that is
actually built for the H is checked. Run from the repository root:
    python3 tools/check_argf.py            # uses make TARGET=F072
    python3 tools/check_argf.py SMITH=1   # extra arguments go to make (the Smith chart build)
Exits non-zero if a call is wrong.
"""
import re, shlex, subprocess, sys

PRINTF = re.compile(r'\b(plot_printf|shell_printf|chprintf|chsnprintf|lcd_printf|vna_snprintf|snprintf)\s*\(')
CONV = re.compile(r'%[-+ #0]*(?:\*|\d+)?(?:\.(?:\*|\d+))?(?:l|ll|h|hh)?([a-zA-Z%])')

def compile_lines():
    out = subprocess.run(['make', '-n', '-B', 'TARGET=F072'] + sys.argv[1:], capture_output=True, text=True).stdout
    for line in out.splitlines():
        if not line.startswith('echo arm-none-eabi-gcc') and not line.startswith('arm-none-eabi-gcc'):
            continue
        if '-c ' not in line:
            continue
        # keep only our own sources, not ChibiOS
        m = re.search(r'\s((?:[\w./-]+/)?[\w-]+\.c)\s*(?:-o|$)', line)
        if not m or m.group(1).startswith(('ChibiOS/', 'FatFs/')):
            continue
        yield line

def preprocess(line):
    line = line.replace('echo ', '', 1)
    argv = shlex.split(line)
    cleaned, skip = [], False
    for i, a in enumerate(argv):
        if skip: skip = False; continue
        if a in ('-o', '-MF'): skip = True; continue
        if a in ('-MD', '-MP', '-c', '-flto', '-fstack-usage') or a.startswith(('-Wa,', '-ggdb')): continue
        cleaned.append(a)
    src = cleaned[-1]
    r = subprocess.run(cleaned + ['-E', '-P', '-o', '-'], capture_output=True, text=True)
    return src, r.stdout

def calls(text):
    for m in PRINTF.finditer(text):
        i, depth = m.end(), 1
        while i < len(text) and depth:
            depth += {'(': 1, ')': -1}.get(text[i], 0)
            i += 1
        yield text[m.start():i]

def fmt_of(call):
    lits = re.findall(r'"((?:[^"\\]|\\.)*)"', call)
    # the format is the first run of adjacent string literals after the opening paren
    head = re.match(r'[^"]*?((?:"(?:[^"\\]|\\.)*"\s*)+)', call)
    return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', head.group(1))) if head else ''

bad = 0
checked = 0
for line in compile_lines():
    src, text = preprocess(line)
    for call in calls(text):
        fmt = fmt_of(call)
        convs = [c for c in CONV.findall(fmt) if c != '%']
        if not convs: continue
        checked += 1
        nf = convs.count('f')
        wrapped = call.count('vna_f32_bits(')
        if any(c in ('F', 'q') for c in convs):
            print(f'{src}: %F/%q is not built into Lite chprintf: {" ".join(call.split())[:110]}'); bad += 1
        if nf and wrapped < nf:
            print(f'{src}: {nf} %f but {wrapped} ARG_F(): {" ".join(call.split())[:110]}'); bad += 1
print(f'check_argf: {checked} printf calls with conversions checked, {bad} problem(s)')
sys.exit(1 if bad else 0)
