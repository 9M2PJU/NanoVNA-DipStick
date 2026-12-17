#!/usr/bin/env python3
"""Run the DipStick UI of a V2_2 DT image in Unicorn and save its screens as PNGs.

Executes the real firmware code: the startup .data copy, the C++ constructors,
then dt_ui_start(), dt_ui_draw() and the input path (dt_host_push_event +
dt_host_input) with scripted jog/touch events. Only hardware-facing functions
are replaced: lcd_bulk (captured into a framebuffer), ili9341_set_madctl
(recorded), flash saves, sweep/calibration waits, delay, touch reads.

Usage: emu_dt.py binary.bin binary.elf outdir [script]
script: comma list of steps: R L C LONG (jog right/left/click/long press),
        CAL (a calibration for 1.5-31 MHz), SWEEP (a sweep finished: a dip at 14.2 MHz),
        STALE (an old range's sweep), FLAG (print dt_sweep_fresh),
        FRESH (set dt_sweep_fresh, as a finished sweep does, without drawing),
        T:x:y (touch, landscape x,y), P:x:y (touch, portrait x,y), SHOT:name,
        TAP:label (touch the middle of the text "label" on the screen),
        EXPECT:title (stop with an error unless the screen's title is "title"),
        EXPECT:#n (the same for the screen number, DT_SCR_* in dt_screens.h),
        TITLE (print the screen's title)

The panel size is not assumed: it is what the firmware draws first (portrait,
320 x 480 on the 4" SAA-2N, 240 x 320 on the 3" SAA-2), and touches are
converted with it. TAP and EXPECT read what the firmware itself built for the
screen (its display list and the model's title), so a walk written with them
works on any layout and fails loudly when it ends up on the wrong screen.
"""
import os, struct, sys
import elfinfo
from unicorn import *
from unicorn.arm_const import *
from PIL import Image

img_path, elf, outdir = sys.argv[1:4]
script = sys.argv[4] if len(sys.argv) > 4 else "SHOT:start,R,SHOT:r1,C,SHOT:c1,LONG,SHOT:back"
os.makedirs(outdir, exist_ok=True)

syms = elfinfo.symbols(elf)
layout = elfinfo.Layouts(elf)               # structure offsets from the debug info, read when first needed
def S(n): return syms[n]

FLASH, APP, RAM = 0x08000000, S('vector_table'), 0x20000000   # app: 0x08004000, Plus4 0x08008000
FLIP = APP == 0x08004000              # the SAA-2N build's default, its panel sits 180 degrees round
RET = 0x08000100                      # return trap (bootloader area, never executed)
code = open(img_path, 'rb').read()
uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
uc.mem_map(FLASH, 256 * 1024)
uc.mem_write(FLASH, b'\xff' * 256 * 1024)          # erased flash: no saved slots or config
uc.mem_map(RAM, 64 * 1024)
uc.mem_map(0x40000000, 0x30000)
uc.mem_map(0xE0000000, 0x100000)
uc.mem_write(APP, code)
# startup: .data copy (bss is already zero)
d0, d1, la = S('_data'), S('_edata'), S('_data_loadaddr')
uc.mem_write(d0, bytes(uc.mem_read(la, d1 - d0)))

state = {'madctl': [], 'touch': None, 'bulks': 0, 'steps': 0}
FB = 640                                          # bigger than any V2 panel
fb = Image.new('RGB', (FB, FB), (255, 0, 255))
extent = [0, 0]

def ret(uc, val=None):
    if val is not None: uc.reg_write(UC_ARM_REG_R0, val & 0xffffffff)
    uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))

def h_lcd_bulk(uc, addr, size, _):
    x, y, w, h = [uc.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)]
    x, y = (x ^ 0x80000000) - 0x80000000 if x & 0x80000000 else x, y
    assert 0 < w * h <= 2048, (x, y, w, h)
    raw = bytes(uc.mem_read(S('ili9341_spi_buffers'), w * h * 2))
    for i in range(w * h):
        v = (raw[2 * i] << 8) | raw[2 * i + 1]          # buffer is byte-swapped RGB565
        px, py = x + i % w, y + i // w
        if 0 <= px < FB and 0 <= py < FB:
            fb.putpixel((px, py), (((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31))
    extent[0] = max(extent[0], x + w); extent[1] = max(extent[1], y + h)
    state['bulks'] += 1
    ret(uc)

def h_madctl(uc, addr, size, _):
    state['madctl'].append(uc.reg_read(UC_ARM_REG_R0) & 0xff); ret(uc)

def h_touch(uc, addr, size, _):
    t = state['touch']
    if t is None: ret(uc, 0); return
    rx, ry = t
    uc.mem_write(uc.reg_read(UC_ARM_REG_R0), struct.pack('<H', rx))
    uc.mem_write(uc.reg_read(UC_ARM_REG_R1), struct.pack('<H', ry))
    state['touch'] = None                                  # one read while held, then lifted
    ret(uc, 1)

def h_ili_bulk(uc, addr, size, _):
    # the V2 driver's own path (text drawn by the host, e.g. the firmware-update screen):
    # same as lcd_bulk, but the pixels are wherever ili9341_spi_buffer points
    x, y, w, h = [uc.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)]
    assert 0 < w * h <= 2048, (x, y, w, h)
    buf = struct.unpack('<I', bytes(uc.mem_read(S('ili9341_spi_buffer'), 4)))[0]
    raw = bytes(uc.mem_read(buf, w * h * 2))
    for i in range(w * h):
        v = (raw[2 * i] << 8) | raw[2 * i + 1]
        px, py = x + i % w, y + i // w
        if 0 <= px < FB and 0 <= py < FB:
            fb.putpixel((px, py), (((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31))
    state['bulks'] += 1
    ret(uc)

def h_ili_fill(uc, addr, size, _):
    x, y, w, h = [uc.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)]
    c = struct.unpack('<I', bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_SP), 4)))[0] & 0xffff
    v = ((c & 0xff) << 8) | (c >> 8)                       # RGB565() colours are byte-swapped
    rgb = (((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)
    fb.paste(rgb, (max(x, 0), max(y, 0), min(x + w, FB), min(y + h, FB)))
    ret(uc)

hooks = {
    'lcd_bulk': h_lcd_bulk,
    'ili9341_bulk': h_ili_bulk,
    'ili9341_fill': h_ili_fill,
    'ili9341_set_madctl': h_madctl,
    'UIHW::touchPosition': h_touch,
}
# What is swept: DipStick's range changes are recorded in current_props and vnaMeasurement (as the V2 does),
# so SWEEP can fill measured[] for the range on screen. Offsets of properties_t and VNAMeasurement come
# from the ELF's debug info (elfinfo.py).
def P(m): return layout.offset('properties_t', m)
def props_range():
    cp = S('current_props')
    f0, = struct.unpack('<q', uc.mem_read(cp + P('_frequency0'), 8)); f1, = struct.unpack('<q', uc.mem_read(cp + P('_frequency1'), 8))
    n, = struct.unpack('<h', uc.mem_read(cp + P('_sweep_points'), 2))
    return f0, f1, n
def set_range(f0=None, f1=None, n=None):
    cp = S('current_props'); o0, o1, on = props_range()
    f0 = o0 if f0 is None else f0; f1 = o1 if f1 is None else f1; n = on if n is None else n
    uc.mem_write(cp + P('_frequency0'), struct.pack('<q', f0)); uc.mem_write(cp + P('_frequency1'), struct.pack('<q', f1))
    uc.mem_write(cp + P('_sweep_points'), struct.pack('<h', n))
    if 'vnaMeasurement' in syms:
        vm = S('vnaMeasurement'); step = (f1 - f0) // (n - 1) if n > 1 else 0
        V = lambda m: vm + layout.offset('VNAMeasurement', m)
        uc.mem_write(V('sweepStartHz'), struct.pack('<q', f0)); uc.mem_write(V('sweepStepHz'), struct.pack('<q', step))
        uc.mem_write(V('sweepPoints'), struct.pack('<i', n))
def h_set_freq(uc, a, s, _):            # UIActions::set_sweep_frequency(SweepParameter r0, freqHz_t r2:r3)
    t = uc.reg_read(UC_ARM_REG_R0); f = uc.reg_read(UC_ARM_REG_R2) | (uc.reg_read(UC_ARM_REG_R3) << 32)
    if t == 0: set_range(f0=f)
    elif t == 1: set_range(f1=f)
    ret(uc, 0)
def h_set_points(uc, a, s, _):
    set_range(n=uc.reg_read(UC_ARM_REG_R0)); ret(uc, 0)
for n, fn in (('UIActions::set_sweep_frequency', h_set_freq), ('UIActions::set_sweep_points', h_set_points)):
    if n in syms: hooks[n] = fn
for n in ['config_save', 'UIActions::config_save', 'UIActions::caldata_save', 'UIActions::set_sweep_frequency',
          'UIActions::set_sweep_points', 'dt_host_sweep_blocking', 'dt_host_collect_blocking', 'delay',
          'UIActions::enterBootload']:
    if n in syms and n not in hooks: hooks[n] = lambda uc, a, s, _: ret(uc, 0)
    else: print('no symbol', n)
for n, fn in hooks.items():
    a = S(n) & ~1
    uc.hook_add(UC_HOOK_CODE, fn, begin=a, end=a)
# ili9341_spi_wait_bulk is a small_function the board code binds at init (not run here):
# bind it (on entry to ui_enter_dfu, the only caller here) to a 'bx lr' stub in RAM above the real 48 KB (object -> vtable -> call)
STUB = RAM + 0xF000
uc.mem_write(STUB, struct.pack('<H', 0x4770))                       # bx lr
uc.mem_write(STUB + 0x10, struct.pack('<I', STUB | 1))              # vtable[0] = call()
def h_bind_wait(uc, addr, size, _):                                  # after the constructors reset it
    uc.mem_write(S('ili9341_spi_wait_bulk'), struct.pack('<I', STUB + 0x10))
uc.hook_add(UC_HOOK_CODE, h_bind_wait, begin=S('ui_enter_dfu') & ~1, end=S('ui_enter_dfu') & ~1)

def on_bad(uc, access, addr, size, value, _):
    print(f'BAD MEMORY access={access} addr={addr:#x} pc={uc.reg_read(UC_ARM_REG_PC):#x} lr={uc.reg_read(UC_ARM_REG_LR):#x} r0={uc.reg_read(UC_ARM_REG_R0):#x}')
    return False
uc.hook_add(UC_HOOK_MEM_INVALID, on_bad)

def call(fn, *args, limit=60_000_000):
    a = fn if isinstance(fn, int) else S(fn)
    regs = [UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3]
    for r, v in zip(regs, args): uc.reg_write(r, v & 0xffffffff)
    uc.reg_write(UC_ARM_REG_SP, 0x2000BF00)
    uc.reg_write(UC_ARM_REG_LR, RET | 1)
    uc.emu_start(a | 1, RET, count=limit)
    pc = uc.reg_read(UC_ARM_REG_PC)
    if pc != RET:
        raise SystemExit(f'{fn}: did not return (pc={pc:#x}): stuck or ran past the step limit')
    return uc.reg_read(UC_ARM_REG_R0)

# C++ constructors, as the reset handler runs them
ia, ie = S('__init_array_start'), S('__init_array_end')
for p in range(ia, ie, 4):
    f = struct.unpack('<I', uc.mem_read(p, 4))[0]
    if f not in (0, 0xffffffff): call(f & ~1)

def shot(name):
    w, h = extent if extent[0] else (FB, FB)
    fb.crop((0, 0, w, h)).save(os.path.join(outdir, name + '.png'))
    print(f'{name}: {w}x{h}  madctl={[hex(m) for m in state["madctl"]]}  strips={state["bulks"]}')

EV = {'R': (3, 1), 'L': (2, 1), 'C': (4, 3), 'LONG': (4, 5)}
def event(btn, typ):
    call(S('dt_host_push_event(UIHW::UIEvent)'), btn | (typ << 8))
    call('dt_host_input')

def raw_for(lx, ly):                    # inverse of read_touch, with the build's defaults
    cal = struct.unpack('<4h', uc.mem_read(S('config') + 20, 8))   # config_t.touch_cal
    px, py = (LW - lx, LH - ly) if FLIP else (lx, ly)     # dt_host.cpp: px = LCD_WIDTH - px
    return int(px * cal[2] / 16 + cal[0]), int(py * cal[3] / 16 + cal[1])

def cstr(a, limit=80):
    b = bytes(uc.mem_read(a, limit)) if a else b''
    return b.split(b'\0')[0].decode('latin-1')

def labels():
    """(text, x, y, w, h) of every text on the screen last built, from DipStick's display list."""
    if 'prims' not in syms: sys.exit('TAP: no display list (prims) in this firmware')
    base = struct.unpack('<I', uc.mem_read(S('prims'), 4))[0]
    n = struct.unpack('<i', uc.mem_read(S('n_prims'), 4))[0]
    size, ts = layout.size('dt_prim_t'), layout.offset('dt_prim_t', 'u.t.s')
    X = [layout.offset('dt_prim_t', k) for k in 'xywh']
    out = []
    for i in range(n):
        a = base + i * size
        if uc.mem_read(a + layout.offset('dt_prim_t', 'type'), 1)[0] != 1: continue      # P_TEXT
        x, y, w, h = (struct.unpack('<h', uc.mem_read(a + o, 2))[0] for o in X)
        out.append((cstr(struct.unpack('<I', uc.mem_read(a + ts, 4))[0]), x, y, w, h))
    return out

def title():
    return cstr(struct.unpack('<I', uc.mem_read(S('M') + layout.offset('dt_model_t', 'title'), 4))[0])

def touch_portrait(x, y):
    # portrait -> landscape, as dt_touch_to_portrait inverts it
    alt = state['madctl'] and state['madctl'][-1] & 0x40   # MX: DipStick's alternative portrait
    x, y = (LW - 1 - y, x) if alt else (y, LH - 1 - x)
    state['touch'] = raw_for(x, y)                         # landscape coordinates, as the panel reports
    call(S('dt_host_push_event(UIHW::UIEvent)'), 1 | (1 << 8))
    call('dt_host_input')

call('dt_ui_start')
call('dt_ui_draw', 0)        # the main loop draws the first screen with the first sweep
if not extent[0]: sys.exit('the firmware drew nothing after dt_ui_start')
PW, PH = extent              # portrait panel, as drawn
LW, LH = PH, PW              # landscape, as the touch panel reports
print(f'panel {PW}x{PH}')
for step in script.split(','):
    if step.startswith('SHOT:'): shot(step[5:])
    elif step == 'CAL':                                    # a saved HF ALL calibration (1.5-31 MHz, 201 points) in use
        set_range(1_500_000, 31_000_000, 201)
        if call('dt_sweep_start') != 1_500_000:          # the firmware reads back what was written
            sys.exit('CAL: dt_sweep_start() does not see the range written to current_props (layout changed?)')
        cp = S('current_props'); st = struct.unpack('<H', uc.mem_read(cp + P('_cal_status'), 2))[0]
        uc.mem_write(cp + P('_cal_status'), struct.pack('<H', st | 0x100))   # CALSTAT_APPLY (common.hpp)
        # ... and saved in slot 0, which is what DipStick's band list checks. The slot address
        # (flash.hpp) and CONFIG_MAGIC (common.hpp) are not in the debug info: the firmware's own
        # get_properties(0) checks them below, with the checksum
        size, csum_at, slot0 = layout.size('properties_t'), P('checksum'), 0x08031000
        b = bytearray(uc.mem_read(cp, size)); b[P('magic'):P('magic') + 4] = struct.pack('<I', 0x8008123c)
        v = 0
        for (w,) in struct.iter_unpack('<I', bytes(b[:size - 8])): v = ((((v << 1) | (v >> 31)) & 0xffffffff) + w) & 0xffffffff
        b[csum_at:csum_at + 4] = struct.pack('<I', v)
        uc.mem_write(slot0, bytes(b)); uc.mem_write(cp, bytes(b))
        if not call('get_properties', 0):
            sys.exit('CAL: the firmware rejects the slot written at 0x08031000 (slot address, CONFIG_MAGIC or checksum changed?)')
        call('dt_host_init()')
    elif step == 'SWEEP':                                  # a sweep of what is swept now finished (the main loop)
        f0, f1, n = props_range(); m = S('measured')
        for i in range(max(n, 0)):                       # an antenna: 50 ohm at 14.2 MHz, X = 300 (f/f0 - f0/f)
            f = f0 + (f1 - f0) * i / max(n - 1, 1); x = 300 * (f / 14.2e6 - 14.2e6 / f)
            g = complex(0, x) / complex(100, x)
            uc.mem_write(m + 8 * i, struct.pack('<ff', g.real, g.imag))
        if 'dt_sweep_fresh' in syms: uc.mem_write(S('dt_sweep_fresh'), b'\x01')   # DT-1.17 and later
        call('dt_ui_draw', 1)
    elif step == 'FRESH':                                  # the current range's sweep finished, nothing drawn
        if 'dt_sweep_fresh' in syms: uc.mem_write(S('dt_sweep_fresh'), b'\x01')
    elif step == 'STALE': call('dt_ui_draw', 1)            # a 'sweep' left over from the previous range
    elif step == 'FLAG': print('dt_sweep_fresh =', uc.mem_read(S('dt_sweep_fresh'), 1)[0] if 'dt_sweep_fresh' in syms else 'none')
    elif step.startswith('TAP:'):
        want = step[4:]
        hits = [l for l in labels() if l[0] == want]
        if not hits:
            sys.exit(f'TAP:{want}: not on the screen ({title()!r}); texts: ' + ', '.join(repr(l[0]) for l in labels()))
        _, x, y, w, h = hits[0]
        touch_portrait(x + w // 2, y + h // 2)
    elif step.startswith('EXPECT:'):
        scr = uc.mem_read(S('M') + layout.offset('dt_model_t', 'screen'), 1)[0]
        want = step[7:]
        if (str(scr) != want[1:]) if want.startswith('#') else (title() != want):
            sys.exit(f'{step}: the screen is {title()!r} (#{scr})')
    elif step == 'TITLE': print('title =', repr(title()))
    elif step.startswith('P:'):
        _, x, y = step.split(':'); touch_portrait(int(x), int(y))
    elif step.startswith('T:'):
        _, x, y = step.split(':')
        state['touch'] = raw_for(int(x), int(y))           # landscape coordinates, as the panel reports
        call(S('dt_host_push_event(UIHW::UIEvent)'), 1 | (1 << 8))
        call('dt_host_input')
    else:
        event(*EV[step])
print('ok')
