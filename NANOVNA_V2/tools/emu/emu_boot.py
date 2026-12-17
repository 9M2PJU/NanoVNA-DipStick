#!/usr/bin/env python3
"""Emulate the V2_2 app image from reset to check its early boot and the rescue path.

Models only what the first instructions touch: flash, RAM, RCC/GPIO and the SCB.
GPIOB IDR reads come from the simulated jog: pins pulled up (1), pressed = 0.
Stops when the PC reaches board::boardInit() (normal boot) or the code writes
SYSRESETREQ to AIRCR (rescue reset). Usage: emu_boot.py image.bin elf [pressed...]
pressed: none | center | right | left
"""
import struct, sys
import elfinfo
from unicorn import *
from unicorn.arm_const import *

img, elf, pressed = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else 'none')
syms = elfinfo.symbols(elf)
BOARDINIT = syms['board::boardInit()']
PINS = {'left': 11, 'center': 12, 'right': 13}

FLASH, APP, RAM = 0x08000000, syms['vector_table'], 0x20000000   # app: 0x08004000, Plus4 0x08008000
GPIOB = 0x40010C00
AIRCR = 0xE000ED0C
MAGIC_ADDR, MAGIC = RAM + 48 * 1024 - 4, 0xDEADBABE

uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
uc.mem_map(FLASH, 256 * 1024)
uc.mem_map(RAM, 64 * 1024)
uc.mem_map(0x40000000, 0x30000)   # APB1/APB2/AHB peripherals
uc.mem_map(0xE0000000, 0x100000)  # system control space
code = open(img, 'rb').read()
uc.mem_write(APP, code)

sp, pc = struct.unpack('<II', code[:8])
log = {'aircr': None, 'magic_write': None, 'gpiob_reads': 0, 'steps': 0}

def on_read(uc, access, addr, size, value, _):
    if addr == GPIOB + 0x08:  # IDR
        v = 0xFFFF
        if pressed in PINS: v &= ~(1 << PINS[pressed])
        uc.mem_write(addr, struct.pack('<I', v))
        log['gpiob_reads'] += 1

def on_write(uc, access, addr, size, value, _):
    if addr == AIRCR:
        log['aircr'] = value
        uc.emu_stop()
    if addr == MAGIC_ADDR:
        log['magic_write'] = value

def on_code(uc, addr, size, _):
    log['steps'] += 1
    if addr == BOARDINIT:
        log['reached'] = 'board::boardInit()'
        uc.emu_stop()

uc.hook_add(UC_HOOK_MEM_READ, on_read, begin=0x40000000, end=0x4002FFFF)
uc.hook_add(UC_HOOK_MEM_WRITE, on_write, begin=0x20000000, end=0xE00FFFFF)
uc.hook_add(UC_HOOK_CODE, on_code, begin=FLASH, end=FLASH + 256 * 1024)
uc.reg_write(UC_ARM_REG_SP, sp)
assert APP <= pc < APP + len(code), f'reset vector {pc:#x} outside the image'
try:
    uc.emu_start(pc | 1, 0, timeout=20_000_000, count=5_000_000)
except UcError as e:
    log['error'] = f'{e} at pc={uc.reg_read(UC_ARM_REG_PC):#x}'
print(f"pressed={pressed:6s} SP={sp:#x} reset={pc:#x} steps={log['steps']} "
      f"gpioB_reads={log['gpiob_reads']} magic={log['magic_write'] and hex(log['magic_write'])} "
      f"AIRCR={log['aircr'] and hex(log['aircr'])} reached={log.get('reached')} error={log.get('error')}")
