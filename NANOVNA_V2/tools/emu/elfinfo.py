"""Symbols and structure layouts from the firmware's ELF, for the emulator scripts.

Offsets come from the debug info (DWARF) the build writes with -g, so a change
to a structure can't leave a script writing to the wrong place: a missing
structure or field stops the script with an error naming it.
GPL v3 or later.
"""
import subprocess, sys
from elftools.elf.elffile import ELFFile


def symbols(elf):
    """name -> address, demangled; each C++ function under its full and its short name."""
    syms = {}
    out = subprocess.run(['arm-none-eabi-nm', '-C', elf], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        p = line.split(' ', 2)
        if len(p) == 3:
            a = int(p[0], 16)
            if '(' in p[2] and not p[2].startswith('('):
                syms.setdefault(p[2].split('(')[0], a)
            syms.setdefault(p[2], a)
    return syms


class Layouts:
    """Structure sizes and member offsets, read on first use. A structure is
    found by its tag or by a typedef name (typedef struct {...} name_t), and a
    member may be a dotted path through nested structures and unions, such as
    'u.t.s'."""

    def __init__(self, elf):
        self.elf, self._types = elf, None

    @staticmethod
    def _strip(die):
        """Follow typedef / const / volatile to the structure or union itself."""
        while die is not None and die.tag in ('DW_TAG_typedef', 'DW_TAG_const_type', 'DW_TAG_volatile_type'):
            if 'DW_AT_type' not in die.attributes:
                return None
            die = die.get_DIE_from_attribute('DW_AT_type')
        return die

    @staticmethod
    def _members(die):
        members = {}
        for m in die.iter_children():
            if m.tag == 'DW_TAG_member' and 'DW_AT_name' in m.attributes:
                loc = m.attributes.get('DW_AT_data_member_location')
                loc = 0 if loc is None else loc.value       # union members have no location: offset 0
                if isinstance(loc, int):
                    members[m.attributes['DW_AT_name'].value.decode()] = (loc, m)
        return members

    def _load(self):
        self._types = {}
        with open(self.elf, 'rb') as f:
            dwarf = ELFFile(f).get_dwarf_info()
            for cu in dwarf.iter_CUs():
                for die in cu.iter_DIEs():
                    name = die.attributes.get('DW_AT_name')
                    if not name:
                        continue
                    name = name.value.decode()
                    if name in self._types:
                        continue
                    if die.tag == 'DW_TAG_typedef':
                        die = self._strip(die)
                        if die is None or die.tag not in ('DW_TAG_structure_type', 'DW_TAG_union_type'):
                            continue
                    elif die.tag not in ('DW_TAG_structure_type', 'DW_TAG_class_type'):
                        continue
                    size = die.attributes.get('DW_AT_byte_size')
                    if not size:
                        continue                      # declarations only: no layout here
                    self._types[name] = (size.value, self._members(die))

    def _type(self, struct):
        if self._types is None:
            self._load()
        if struct not in self._types:
            sys.exit(f'elfinfo: no layout for {struct} in {self.elf} (built without -g, or renamed?)')
        return self._types[struct]

    def size(self, struct):
        return self._type(struct)[0]

    def offset(self, struct, member):
        members, off = self._type(struct)[1], 0
        parts = member.split('.')
        for i, part in enumerate(parts):
            if part not in members:
                sys.exit(f'elfinfo: {struct} has no member {".".join(parts[:i + 1])} (renamed?)')
            loc, die = members[part]
            off += loc
            if i < len(parts) - 1:
                inner = self._strip(die.get_DIE_from_attribute('DW_AT_type'))
                if inner is None or inner.tag not in ('DW_TAG_structure_type', 'DW_TAG_union_type'):
                    sys.exit(f'elfinfo: {struct}.{".".join(parts[:i + 1])} is not a structure')
                members = self._members(inner)
        return off
