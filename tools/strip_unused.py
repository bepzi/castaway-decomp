#!/usr/bin/env python3

###
# Removes the functions that the game doesn't have from a compiled object, as the PS2 version's linker did
#
# Usage:
#   python3 tools/strip_unused.py OBJECT SPLIT_OBJECT OUTPUT
###

import argparse
from bisect import bisect_right
from pathlib import Path
import struct

SHT_SYMTAB = 2
SHT_REL = 9
STB_LOCAL = 0
STB_GLOBAL = 1
STT_FUNC = 2
STT_SECTION = 3
R_MIPS_32 = 2
R_MIPS_26 = 4
R_MIPS_HI16 = 5
R_MIPS_LO16 = 6

# The linker cleared an unused function in steps of eight bytes. One with an odd number of instructions kept its last,
# without the address that belongs into it.
STRIP_STEP = 8


class ObjectFile:
    """A little-endian ELF32 object, edited in place: sections only get smaller, so nothing in the file moves."""

    HEADER = struct.Struct("<10I")
    SYMBOL = struct.Struct("<IIIBBH")
    REL = struct.Struct("<II")

    def __init__(self, path: Path) -> None:
        self.data = bytearray(path.read_bytes())
        (self.table,) = struct.unpack_from("<I", self.data, 32)
        count, names = struct.unpack_from("<HH", self.data, 48)
        self.sections = [
            list(self.HEADER.unpack_from(self.data, self.table + i * self.HEADER.size)) for i in range(count)
        ]
        self.section_names = [self.string(names, section[0]) for section in self.sections]
        self.text = self.section_names.index(".text")

        symtab = next(section for section in self.sections if section[1] == SHT_SYMTAB)
        self.symbol_offset = symtab[4]
        self.symbols = [
            list(self.SYMBOL.unpack_from(self.data, offset))
            for offset in range(symtab[4], symtab[4] + symtab[5], self.SYMBOL.size)
        ]
        self.symbol_names = [self.string(symtab[6], symbol[0]) for symbol in self.symbols]

    def string(self, table: int, offset: int) -> str:
        start = self.sections[table][4] + offset
        return self.data[start : self.data.index(0, start)].decode("ascii")

    def is_function(self, symbol: list) -> bool:
        return symbol[3] & 0xF == STT_FUNC and symbol[5] == self.text

    def function_names(self) -> set:
        return {name for name, symbol in zip(self.symbol_names, self.symbols) if self.is_function(symbol)}

    def resize(self, section: int, size: int) -> None:
        self.sections[section][5] = size
        self.HEADER.pack_into(self.data, self.table + section * self.HEADER.size, *self.sections[section])

    def write_symbols(self) -> None:
        for i, symbol in enumerate(self.symbols):
            self.SYMBOL.pack_into(self.data, self.symbol_offset + i * self.SYMBOL.size, *symbol)


class Removal:
    """Which parts of .text go, and where the rest ends up."""

    def __init__(self, functions: list) -> None:
        self.functions = sorted(functions)
        self.ranges = [(start, start + (end - start) // STRIP_STEP * STRIP_STEP) for start, end in self.functions]
        self.starts = [start for start, _ in self.ranges]
        self.removed = [0]
        for start, end in self.ranges:
            self.removed.append(self.removed[-1] + end - start)

    def is_unused(self, offset: int) -> bool:
        i = bisect_right(self.starts, offset)
        return i > 0 and offset < self.functions[i - 1][1]

    def is_removed(self, offset: int) -> bool:
        i = bisect_right(self.starts, offset)
        return i > 0 and offset < self.ranges[i - 1][1]

    def moved(self, offset: int) -> int:
        i = bisect_right(self.starts, offset)
        if self.is_removed(offset):
            offset = self.starts[i - 1]
            i -= 1
        return offset - self.removed[i]


def sign_extend(value: int) -> int:
    return (value & 0xFFFF) - ((value & 0x8000) << 1)


def move_references(obj: ObjectFile, base: int, relocations: list, removal: Removal) -> None:
    """Update the offsets into .text that instructions and data keep in place."""

    def word(offset: int) -> int:
        return struct.unpack_from("<I", obj.data, base + offset)[0]

    def set_bits(offset: int, mask: int, value: int) -> None:
        struct.pack_into("<I", obj.data, base + offset, word(offset) & ~mask | value & mask)

    high = []
    for offset, info in relocations:
        symbol = obj.symbols[info >> 8]
        if symbol[3] & 0xF != STT_SECTION or symbol[5] != obj.text:
            continue
        kind = info & 0xFF
        if kind == R_MIPS_32:
            set_bits(offset, 0xFFFFFFFF, removal.moved(word(offset)))
        elif kind == R_MIPS_26:
            set_bits(offset, 0x03FFFFFF, removal.moved((word(offset) & 0x03FFFFFF) << 2) >> 2)
        elif kind == R_MIPS_HI16:
            high.append(offset)
        elif kind == R_MIPS_LO16 and high:
            target = removal.moved(((word(high[-1]) & 0xFFFF) << 16) + sign_extend(word(offset)))
            for high_offset in high:
                set_bits(high_offset, 0xFFFF, (target + 0x8000) >> 16)
            set_bits(offset, 0xFFFF, target)
            high = []


def strip_unused(obj: ObjectFile, used: set) -> None:
    unused = [
        symbol for name, symbol in zip(obj.symbol_names, obj.symbols) if obj.is_function(symbol) and name not in used
    ]
    removal = Removal([(symbol[1], symbol[1] + symbol[2]) for symbol in unused])

    for i, section in enumerate(obj.sections):
        if section[1] != SHT_REL:
            continue
        base = obj.sections[section[7]][4]
        relocations = [obj.REL.unpack_from(obj.data, section[4] + j) for j in range(0, section[5], obj.REL.size)]
        if section[7] == obj.text:
            relocations = [(offset, info) for offset, info in relocations if not removal.is_unused(offset)]
        move_references(obj, base, relocations, removal)
        if section[7] == obj.text:
            for j, (offset, info) in enumerate(relocations):
                obj.REL.pack_into(obj.data, section[4] + j * obj.REL.size, removal.moved(offset), info)
            obj.resize(i, len(relocations) * obj.REL.size)

    text = obj.sections[obj.text]
    for start, end in reversed(removal.ranges):
        size = text[5]
        obj.data[text[4] + start : text[4] + size - (end - start)] = obj.data[text[4] + end : text[4] + size]
        obj.resize(obj.text, size - (end - start))

    for symbol in obj.symbols:
        if symbol in unused and symbol[3] >> 4 != STB_LOCAL:
            # Another unit has it
            symbol[1:] = [0, 0, STB_GLOBAL << 4, 0, 0]
        elif symbol[5] == obj.text:
            symbol[1] = removal.moved(symbol[1])
    obj.write_symbols()


def main() -> None:
    parser = argparse.ArgumentParser(description="Removes the functions that the game doesn't have from an object")
    parser.add_argument("object", type=Path, help="Compiled object")
    parser.add_argument("split_object", type=Path, help="The same unit, split from the game")
    parser.add_argument("output", type=Path, help="Object to write")
    args = parser.parse_args()

    obj = ObjectFile(args.object)
    strip_unused(obj, ObjectFile(args.split_object).function_names())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(obj.data)


if __name__ == "__main__":
    main()
