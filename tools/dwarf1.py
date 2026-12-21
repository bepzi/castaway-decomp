#!/usr/bin/env python3
"""A reader of DWARF 1.1 as Metrowerks CodeWarrior (MWCC) writes it for PowerPC, and of the ELF around it.

For any GameCube/Wii-era program or object built by MWCC with debug information (`-sym on`): a linked image with
its `.debug` and `.line` sections, or a relocatable object.

    from dwarf1 import Elf, Dwarf
    elf = Elf(path_or_bytes)              # a linked ELF or an object (.o), 32-bit big-endian
    dw = Dwarf(elf)
    f = dw.function_at(0x8010E240)        # a Die
    f.name, f.mangled, f.low_pc, f.high_pc, f.type, f.member_of, f.global_refs
    for c in f.children: c.tag_name, c.name, c.type, c.location
    dw.lines_in(f.low_pc, f.high_pc)      # [(address, line)] from .line
    dw.audit()                            # what the reader could not account for (empty when it read everything)
    elf.symbols, elf.objects, elf.relocations(".text"), elf.mwcats()   # the rest of the ELF's symbolic data

    dwarf1.py ELF audit                   the audit and the counts of every tag and attribute
    dwarf1.py ELF fn NAME|ADDRESS         everything the ELF says about one function
    dwarf1.py ELF die OFFSET              one entry and its children, attribute by attribute
    dwarf1.py ELF cus                     the compile units in order, with their code ranges

Every entry keeps every attribute in the order written, as (code, value) pairs, so an
attribute that repeats (a function's list of referenced globals) and one this file has no name for both survive;
null entries are recorded; `audit()` proves that every byte of .debug and .line was consumed. The decoded views
(`type`, `location`, `elements`, `array`, ...) are computed from those pairs and never replace them.

This module only reads and decodes. What the data means for the source it came from (which functions were
inline, what a weak symbol implies, how code and DWARF combine) belongs to its callers.

Container parsing (sections, names, the ELF header) is pyelftools'; DWARF 1 is not something pyelftools reads
(it starts at DWARF 2), so the entries and the line table are parsed here. In a relocatable object the
relocations of .debug and .line are applied first, and `Dwarf.reloc_at()` says which section an address is in.
"""

import bisect
import io
import struct
import sys
from collections import Counter, namedtuple
from pathlib import Path

try:
    from elftools.elf.elffile import ELFFile
except ImportError:  # run outside the virtual environment that has pyelftools: use one found above this file
    for _dir in Path(__file__).resolve().parents:
        _found = sorted((_dir / ".venv" / "lib").glob("python*/site-packages/elftools"))
        if _found:
            sys.path.append(str(_found[-1].parent))
            break
    from elftools.elf.elffile import ELFFile

# ---------------------------------------------------------------------------------------------- names

TAG_PADDING = 0x00
TAG_ARRAY_TYPE = 0x01
TAG_CLASS_TYPE = 0x02
TAG_ENTRY_POINT = 0x03
TAG_ENUMERATION_TYPE = 0x04
TAG_FORMAL_PARAMETER = 0x05
TAG_GLOBAL_SUBROUTINE = 0x06
TAG_GLOBAL_VARIABLE = 0x07
TAG_LABEL = 0x0A
TAG_LEXICAL_BLOCK = 0x0B
TAG_LOCAL_VARIABLE = 0x0C
TAG_MEMBER = 0x0D
TAG_POINTER_TYPE = 0x0F
TAG_REFERENCE_TYPE = 0x10
TAG_COMPILE_UNIT = 0x11
TAG_STRING_TYPE = 0x12
TAG_STRUCTURE_TYPE = 0x13
TAG_SUBROUTINE = 0x14
TAG_SUBROUTINE_TYPE = 0x15
TAG_TYPEDEF = 0x16
TAG_UNION_TYPE = 0x17
TAG_UNSPECIFIED_PARAMETERS = 0x18
TAG_VARIANT = 0x19
TAG_COMMON_BLOCK = 0x1A
TAG_COMMON_INCLUSION = 0x1B
TAG_INHERITANCE = 0x1C
TAG_INLINED_SUBROUTINE = 0x1D
TAG_MODULE = 0x1E
TAG_PTR_TO_MEMBER_TYPE = 0x1F
TAG_SET_TYPE = 0x20
TAG_SUBRANGE_TYPE = 0x21
TAG_WITH_STMT = 0x22

TAG_NAMES = {v: k[4:].lower() for k, v in list(globals().items()) if k.startswith("TAG_")}
FUNCTION_TAGS = (TAG_GLOBAL_SUBROUTINE, TAG_SUBROUTINE)
RECORD_TAGS = (TAG_CLASS_TYPE, TAG_STRUCTURE_TYPE, TAG_UNION_TYPE)
VARIABLE_TAGS = (TAG_GLOBAL_VARIABLE, TAG_LOCAL_VARIABLE)

FORM_ADDR, FORM_REF, FORM_BLOCK2, FORM_BLOCK4, FORM_DATA2, FORM_DATA4, FORM_DATA8, FORM_STRING = range(1, 9)
FORM_NAMES = {1: "addr", 2: "ref", 3: "block2", 4: "block4", 5: "data2", 6: "data4", 7: "data8", 8: "string"}

# Attribute numbers (the code in the file is number << 4 | form). 0x200 and up are MWCC's own.
ATTR_NAMES = {
    0x01: "sibling", 0x02: "location", 0x03: "name", 0x05: "fund_type", 0x06: "mod_fund_type",
    0x07: "user_def_type", 0x08: "mod_u_d_type", 0x09: "ordering", 0x0A: "subscr_data", 0x0B: "byte_size",
    0x0C: "bit_offset", 0x0D: "bit_size", 0x0F: "element_list", 0x10: "stmt_list", 0x11: "low_pc",
    0x12: "high_pc", 0x13: "language", 0x14: "member", 0x15: "discr", 0x16: "discr_value",
    0x19: "string_length", 0x1A: "common_reference", 0x1B: "comp_dir", 0x1C: "const_value",
    0x1D: "containing_type", 0x1E: "default_value", 0x1F: "friends", 0x20: "inline", 0x21: "is_optional",
    0x22: "lower_bound", 0x23: "program", 0x24: "private", 0x25: "producer", 0x26: "protected",
    0x27: "prototyped", 0x28: "public", 0x29: "pure_virtual", 0x2A: "return_addr", 0x2B: "specification",
    0x2C: "start_scope", 0x2E: "stride_size", 0x2F: "upper_bound", 0x30: "virtual",
    0x200: "mw_mangled", 0x201: "mw_restore_sp", 0x202: "mw_global_ref", 0x203: "mw_global_ref_by_name",
    0x234: "mw_dwarf2_location",
}

# The attribute codes MWCC writes (number << 4 | form), by name.
AT_SIBLING = 0x0012
AT_LOCATION = 0x0023
AT_NAME = 0x0038
AT_FUND_TYPE = 0x0055
AT_MOD_FUND_TYPE = 0x0063
AT_USER_DEF_TYPE = 0x0072
AT_MOD_U_D_TYPE = 0x0083
AT_SUBSCR_DATA = 0x00A3
AT_BYTE_SIZE = 0x00B6
AT_BIT_OFFSET = 0x00C5
AT_BIT_SIZE = 0x00D6
AT_ELEMENT_LIST = 0x00F4
AT_STMT_LIST = 0x0106
AT_LOW_PC = 0x0111
AT_HIGH_PC = 0x0121
AT_LANGUAGE = 0x0136
AT_MEMBER = 0x0142            # a function -> the class it is a member of
AT_CONTAINING_TYPE = 0x01D2   # a pointer to member -> the class
AT_PRIVATE = 0x0248
AT_PRODUCER = 0x0258
AT_PROTECTED = 0x0268
AT_PUBLIC = 0x0288
AT_RETURN_ADDR = 0x02A3       # MWCC: where the hidden pointer of a class returned by value arrives (r3)
AT_MW_MANGLED = 0x2008
AT_MW_GLOBAL_REF = 0x2022     # one per global (or static, or vtable) the function refers to
AT_MW_DWARF2_LOCATION = 0x2343  # the register pair of a 64-bit local, as a DWARF 2 expression

TYPE_ATTRS = (AT_FUND_TYPE, AT_MOD_FUND_TYPE, AT_USER_DEF_TYPE, AT_MOD_U_D_TYPE)

MOD_POINTER, MOD_REFERENCE, MOD_CONST, MOD_VOLATILE = 1, 2, 3, 4
MOD_NAMES = {1: "*", 2: "&", 3: "const", 4: "volatile"}

FT_POINTER, FT_VOID = 0x0D, 0x14
FUND_NAMES = {
    0x0001: "char", 0x0002: "signed char", 0x0003: "unsigned char", 0x0004: "short", 0x0005: "signed short",
    0x0006: "unsigned short", 0x0007: "int", 0x0008: "signed int", 0x0009: "unsigned int", 0x000A: "long",
    0x000B: "signed long", 0x000C: "unsigned long", 0x000D: "void *", 0x000E: "float", 0x000F: "double",
    0x0010: "long double", 0x0011: "complex", 0x0012: "double complex", 0x0014: "void", 0x0015: "bool",
    0x0016: "long double complex", 0x0017: "label",
    0x8008: "long long", 0x8108: "signed long long", 0x8208: "unsigned long long",
}

LANGUAGE_NAMES = {1: "C89", 2: "C", 3: "Ada83", 4: "C++", 5: "Cobol74", 6: "Cobol85", 7: "Fortran77",
                  8: "Fortran90", 9: "Pascal83", 10: "Modula2"}

OP_REG, OP_BASEREG, OP_ADDR, OP_CONST, OP_DEREF2, OP_DEREF4, OP_ADD = range(1, 8)
OP_NAMES = {1: "reg", 2: "basereg", 3: "addr", 4: "const", 5: "deref2", 6: "deref4", 7: "add"}
NO_REGISTER = 0xFFFFFFFF  # MWCC: the variable has no register (it was optimised away)

# ---------------------------------------------------------------------------------------------- ELF

Section = namedtuple("Section", "index name type flags addr offset size link info addralign entsize")
Symbol = namedtuple("Symbol", "index name value size type bind other shndx")
Reloc = namedtuple("Reloc", "offset type sym addend")
ObjectFile = namedtuple("ObjectFile", "name first last sections")  # symbol index range; {shndx: [start address]}

SHT_PROGBITS, SHT_SYMTAB, SHT_RELA, SHT_NOBITS = 1, 2, 4, 8
SHF_ALLOC = 2
STT_NOTYPE, STT_OBJECT, STT_FUNC, STT_SECTION, STT_FILE = range(5)
STB_LOCAL, STB_GLOBAL, STB_WEAK = range(3)
SHN_UNDEF, SHN_LORESERVE = 0, 0xFF00


class Elf:
    """A 32-bit big-endian PowerPC ELF: a linked image or a relocatable object."""

    def __init__(self, src):
        if isinstance(src, (bytes, bytearray)):
            self.path, self.data = None, bytes(src)
        else:
            self.path = Path(src)
            self.data = self.path.read_bytes()
        name = self.path or "<bytes>"
        try:
            self.file = ef = ELFFile(io.BytesIO(self.data))
        except Exception as ex:  # pyelftools' ELFError and what a truncated file raises
            raise ValueError("%s: not an ELF (%s)" % (name, ex)) from None
        if ef.elfclass != 32 or ef.little_endian:
            raise ValueError("%s: expected a 32-bit big-endian ELF" % name)
        self.relocatable = ef["e_type"] == "ET_REL"
        # The section headers as the ten words of the file (name offset, type, flags, address, offset, size,
        # link, info, alignment, entry size), for code that indexes them; `sections` names the fields.
        shoff, shnum, shentsize = ef["e_shoff"], ef["e_shnum"], ef["e_shentsize"]
        self.headers = [struct.unpack_from(">10I", self.data, shoff + i * shentsize) for i in range(shnum)]
        self.sections = [Section(i, sec.name, *h[1:]) for i, (sec, h) in enumerate(zip(ef.iter_sections(), self.headers))]
        self._symbols = self._objects = None
        self._relocs = {}

    # ---- sections
    def section(self, name):
        """The first section of that name, or None."""
        return next((s for s in self.sections if s.name == name), None)

    def section_data(self, sec):
        """The bytes of a section (a Section, a name or an index); b"" for NOBITS and for a missing one."""
        if isinstance(sec, str):
            sec = self.section(sec)
        elif isinstance(sec, int):
            sec = self.sections[sec]
        if sec is None or sec.type == SHT_NOBITS:
            return b""
        return self.data[sec.offset:sec.offset + sec.size]

    def section_map(self):
        """{name: (address, file offset, size)}; the last section of a name wins, as in a dict comprehension."""
        return {s.name: (s.addr, s.offset, s.size) for s in self.sections}

    def read(self, addr, n):
        """Up to n bytes at a virtual address of an allocated section with contents, or None."""
        for s in self.sections:
            if s.type == SHT_PROGBITS and s.flags & SHF_ALLOC and s.addr <= addr < s.addr + s.size:
                o = s.offset + addr - s.addr
                return self.data[o:o + min(n, s.addr + s.size - addr)]
        return None

    # ---- symbols
    @property
    def symbols(self):
        """Every symbol of .symtab, in order (index 0 is the null symbol)."""
        if self._symbols is None:
            out = []
            st = next((s for s in self.sections if s.type == SHT_SYMTAB), None)
            if st is not None:
                strs = self.section_data(st.link)
                d = self.section_data(st)
                for i, (n, value, size, info, other, shndx) in enumerate(struct.iter_unpack(">IIIBBH", d)):
                    out.append(Symbol(i, _cstr(strs, n), value, size, info & 15, info >> 4, other, shndx))
            self._symbols = out
        return self._symbols

    @property
    def objects(self):
        """The object files of a linked image, from its STT_FILE symbols: each is followed by the section
        symbols of that object (where its part of every section starts; an object with several .text
        sections has several) and by its local symbols."""
        if self._objects is None:
            out, cur = [], None
            syms = self.symbols
            for s in syms:
                if s.bind != STB_LOCAL:
                    break
                if s.type == STT_FILE:
                    if cur:
                        out.append(ObjectFile(cur[0], cur[1], s.index, cur[2]))
                    cur = (s.name, s.index, {})
                elif s.type == STT_SECTION and cur is not None:
                    cur[2].setdefault(s.shndx, []).append(s.value)
            if cur:
                last = next((s.index for s in syms if s.bind != STB_LOCAL), len(syms))
                out.append(ObjectFile(cur[0], cur[1], last, cur[2]))
            self._objects = out
        return self._objects

    # ---- relocations
    def relocations(self, sec):
        """[Reloc] of every SHT_RELA section that applies to `sec` (a Section, a name or an index)."""
        if isinstance(sec, str):
            sec = self.section(sec)
        elif isinstance(sec, int):
            sec = self.sections[sec]
        if sec is None:
            return []
        if sec.index not in self._relocs:
            out = []
            for s in self.sections:
                if s.type == SHT_RELA and s.info == sec.index:
                    out.extend(Reloc(o, info & 0xFF, info >> 8, add)
                               for o, info, add in struct.iter_unpack(">IIi", self.section_data(s)))
            self._relocs[sec.index] = out
        return self._relocs[sec.index]

    def resolved_relocations(self, prefix=""):
        """(offset, type, value of the symbol + addend) of every relocation of the SHT_RELA sections named
        `.rela<prefix>...`, in section order: what each relocated word points at in a linked image."""
        syms = self.symbols
        for s in self.sections:
            if s.type == SHT_RELA and s.name.startswith(".rela" + prefix):
                for o, info, add in struct.iter_unpack(">IIi", self.section_data(s)):
                    yield o, info & 0xFF, (syms[info >> 8].value + add) & 0xFFFFFFFF

    def rela_sections(self):
        """[(the SHT_RELA Section, the Section it applies to)] in section order."""
        return [(s, self.sections[s.info]) for s in self.sections if s.type == SHT_RELA]

    def relocated(self, sec):
        """(the bytes of `sec` with its 32-bit address relocations applied, {offset: Reloc}). MWCC relocates
        .debug and .line of an object with R_PPC_ADDR32 / R_PPC_UADDR32 only; any other type is left alone."""
        d = bytearray(self.section_data(sec))
        at = {}
        syms = self.symbols
        for r in self.relocations(sec):
            at[r.offset] = r
            if r.type in (1, 24) and r.offset + 4 <= len(d):  # R_PPC_ADDR32, R_PPC_UADDR32
                struct.pack_into(">I", d, r.offset, (syms[r.sym].value + r.addend) & 0xFFFFFFFF)
        return bytes(d), at

    # ---- MWCC's code address table
    def mwcats(self):
        """[(kind, size, address)] of .mwcats.text: one record per function of a linked image, including the
        functions that have no DWARF. In an object the address is a relocation, applied here."""
        sec = self.section(".mwcats.text")
        if sec is None:
            return []
        d, _ = self.relocated(sec) if self.relocatable else (self.section_data(sec), None)
        return [(w >> 24, w & 0xFFFFFF, a) for w, a in struct.iter_unpack(">II", d[:len(d) & ~7])]


def _cstr(d, off):
    return d[off:d.index(b"\0", off)].decode("latin-1")


# ---------------------------------------------------------------------------------------------- decoded views

class Type(namedtuple("Type", "mods fund ref")):
    """`mods` (outermost first: a pointer to const char is (MOD_POINTER, MOD_CONST)) applied to a fundamental
    type (`fund`, a number of FUND_NAMES) or to the entry at offset `ref`. Exactly one of fund/ref is set."""
    __slots__ = ()

    @property
    def fund_name(self):
        return None if self.fund is None else FUND_NAMES.get(self.fund, "fund_0x%04X" % self.fund)


Location = namedtuple("Location", "kind value base ops raw")
Location.__doc__ = """A decoded location expression.
    kind   'reg'     value = register number (0-31 r, 32-63 f; NO_REGISTER when there is none)
           'stack'   value = offset from register `base` (r1)
           'addr'    value = absolute address (globals and statics)
           'offset'  value = offset in the enclosing object (members and base classes)
           'other'   anything else: read `ops`
    ops    [(operation number, operand or None)], raw: the bytes"""

Subscript = namedtuple("Subscript", "index_type low high")  # low/high: a number, or bytes of an expression
ArrayInfo = namedtuple("ArrayInfo", "subscripts element ordering")
LineUnit = namedtuple("LineUnit", "offset length base entries")  # entries: [(address, line, column)]


def decode_type(attrs):
    """The Type among (code, value) pairs, or None (a function returning void has none)."""
    for at, v in attrs:
        if at == AT_FUND_TYPE:
            return Type((), v, None)
        if at == AT_USER_DEF_TYPE:
            return Type((), None, v)
        if at == AT_MOD_FUND_TYPE:
            return Type(tuple(v[:-2]), struct.unpack_from(">H", v, len(v) - 2)[0], None)
        if at == AT_MOD_U_D_TYPE:
            return Type(tuple(v[:-4]), None, struct.unpack_from(">I", v, len(v) - 4)[0])
    return None


def decode_location(raw):
    ops, p = [], 0
    while p < len(raw):
        op = raw[p]
        if op in (OP_REG, OP_BASEREG, OP_ADDR, OP_CONST) and p + 5 <= len(raw):
            ops.append((op, struct.unpack_from(">I", raw, p + 1)[0]))
            p += 5
        else:
            ops.append((op, None))
            p += 1
    shape = tuple(o for o, _ in ops)
    if shape == (OP_REG,):
        return Location("reg", ops[0][1], None, ops, raw)
    if shape == (OP_BASEREG, OP_CONST, OP_ADD):
        return Location("stack", _s32(ops[1][1]), ops[0][1], ops, raw)
    if shape == (OP_ADDR,):
        return Location("addr", ops[0][1], None, ops, raw)
    if shape == (OP_CONST, OP_ADD):
        return Location("offset", ops[0][1], None, ops, raw)
    return Location("other", None, ops[0][1] if ops and ops[0][0] == OP_BASEREG else None, ops, raw)


def register_name(n):
    if n == NO_REGISTER:
        return "none"
    return "r%d" % n if n < 32 else "f%d" % (n - 32) if n < 64 else "reg%d" % n


def decode_elements(raw):
    """[(name, value)] of an enumeration, in the order MWCC wrote them (declaration order)."""
    out, p = [], 0
    while p + 4 < len(raw):
        v, = struct.unpack_from(">i", raw, p)
        e = raw.index(b"\0", p + 4)
        out.append((raw[p + 4:e].decode("latin-1"), v))
        p = e + 1
    return out


def decode_subscripts(raw):
    """(the Subscripts of an array type outermost first, its element Type)."""
    subs, element, p = [], None, 0
    while p < len(raw):
        fmt = raw[p]
        p += 1
        if fmt == 8:  # FMT_ET: the element type, written as a type attribute
            at, = struct.unpack_from(">H", raw, p)
            p += 2
            form = at & 15
            if form == FORM_DATA2:
                v, = struct.unpack_from(">H", raw, p)
                p += 2
            elif form == FORM_REF:
                v, = struct.unpack_from(">I", raw, p)
                p += 4
            elif form == FORM_BLOCK2:
                n, = struct.unpack_from(">H", raw, p)
                v = raw[p + 2:p + 2 + n]
                p += 2 + n
            else:
                raise ValueError("array element type with form %d" % form)
            element = decode_type([(at, v)])
            continue
        if fmt > 7:
            raise ValueError("subscript format %d" % fmt)
        if fmt & 4:  # the index type is a user type
            it = Type((), None, struct.unpack_from(">I", raw, p)[0])
            p += 4
        else:
            it = Type((), struct.unpack_from(">H", raw, p)[0], None)
            p += 2
        bounds = []
        for is_expr in (fmt & 2, fmt & 1):
            if is_expr:
                n, = struct.unpack_from(">H", raw, p)
                bounds.append(raw[p + 2:p + 2 + n])
                p += 2 + n
            else:
                bounds.append(struct.unpack_from(">i", raw, p)[0])
                p += 4
        subs.append(Subscript(it, bounds[0], bounds[1]))
    return subs, element


def decode_dwarf2_registers(raw):
    """[(register number, byte count)] of MWCC's DWARF 2 expression for a variable split over registers
    (DW_OP_regN, DW_OP_piece n, ...), high word first; None when it is anything else."""
    out, p = [], 0
    while p < len(raw):
        if not 0x50 <= raw[p] <= 0x6F or p + 2 >= len(raw) or raw[p + 1] != 0x93 or raw[p + 2] & 0x80:
            return None
        out.append((raw[p] - 0x50, raw[p + 2]))
        p += 3
    return out


def _s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


# ---------------------------------------------------------------------------------------------- entries

class Die:
    """One debugging information entry. `attrs` is everything it holds: [(code, value)] in file order, code
    being number << 4 | form; values are int (addr, ref, data), str (string) or bytes (blocks, data8)."""
    __slots__ = ("offset", "length", "tag", "attrs", "parent", "children", "dwarf")

    def __init__(self, offset, length, tag, attrs, dwarf):
        self.offset, self.length, self.tag, self.attrs, self.dwarf = offset, length, tag, attrs, dwarf
        self.parent = None
        self.children = []

    def __repr__(self):
        return "<Die 0x%X %s %s>" % (self.offset, self.tag_name, self.name or "")

    # ---- raw access
    def get(self, code, default=None):
        """The first value of an attribute code."""
        for at, v in self.attrs:
            if at == code:
                return v
        return default

    def all(self, code):
        """Every value of an attribute code, in order."""
        return [v for at, v in self.attrs if at == code]

    def by_number(self, number):
        """Every value of an attribute number whatever its form (number = code >> 4)."""
        return [v for at, v in self.attrs if at >> 4 == number]

    def has(self, code):
        return any(at == code for at, _ in self.attrs)

    def attr_dict(self):
        """{code: value}; a repeated attribute keeps its last value. For code written against the older
        readers: use `attrs`/`all()` where repeats matter (AT_MW_GLOBAL_REF)."""
        return dict(self.attrs)

    def attr_offset(self, code):
        """The offset in .debug of the value of the first attribute `code` (to look up its relocation)."""
        d, p = self.dwarf.debug, self.offset + 6
        end = self.offset + self.length
        while p + 2 <= end:
            at, = struct.unpack_from(">H", d, p)
            p += 2
            if at == code:
                return p
            p = _skip(d, p, at & 15)
        return None

    # ---- common attributes
    @property
    def tag_name(self):
        return TAG_NAMES.get(self.tag, "tag_0x%04X" % self.tag)

    @property
    def name(self):
        return self.get(AT_NAME)

    @property
    def mangled(self):
        return self.get(AT_MW_MANGLED)

    @property
    def low_pc(self):
        return self.get(AT_LOW_PC)

    @property
    def high_pc(self):
        return self.get(AT_HIGH_PC)

    @property
    def byte_size(self):
        return self.get(AT_BYTE_SIZE)

    @property
    def type(self):
        """The Type of a variable, member, parameter, typedef or base class; a function's return type."""
        return decode_type(self.attrs)

    @property
    def location(self):
        raw = self.get(AT_LOCATION)
        return None if raw is None else decode_location(raw)

    @property
    def access(self):
        """'public', 'protected' or 'private' of a member or base class; None when MWCC wrote none."""
        for at, _ in self.attrs:
            if at == AT_PUBLIC:
                return "public"
            if at == AT_PROTECTED:
                return "protected"
            if at == AT_PRIVATE:
                return "private"
        return None

    @property
    def bits(self):
        """(bit offset, bit size) of a bit-field member, else None."""
        size = self.get(AT_BIT_SIZE)
        return None if size is None else (self.get(AT_BIT_OFFSET, 0), size)

    # ---- functions
    @property
    def is_function(self):
        return self.tag in FUNCTION_TAGS

    @property
    def is_static(self):
        """Internal linkage: a `static` function (TAG_subroutine) or variable (TAG_local_variable at an address)."""
        return self.tag in (TAG_SUBROUTINE, TAG_LOCAL_VARIABLE)

    @property
    def member_of(self):
        """The class entry a member function belongs to (an offset), or None."""
        return self.get(AT_MEMBER)

    @property
    def global_refs(self):
        """Offsets of the variable entries this function refers to, in the order MWCC listed them."""
        return self.all(AT_MW_GLOBAL_REF)

    @property
    def returns_in_memory(self):
        """True for a function that returns a class by value through a hidden pointer."""
        return self.has(AT_RETURN_ADDR)

    @property
    def params(self):
        return [c for c in self.children if c.tag == TAG_FORMAL_PARAMETER]

    @property
    def locals(self):
        return [c for c in self.children if c.tag == TAG_LOCAL_VARIABLE]

    @property
    def register_pair(self):
        """[(register, bytes)] of a 64-bit local held in two registers, high word first; else None."""
        raw = self.get(AT_MW_DWARF2_LOCATION)
        return None if raw is None else decode_dwarf2_registers(raw)

    # ---- types
    @property
    def bases(self):
        return [c for c in self.children if c.tag == TAG_INHERITANCE]

    @property
    def members(self):
        return [c for c in self.children if c.tag == TAG_MEMBER]

    @property
    def static_members(self):
        """MWCC writes a class's static data members as TAG_typedef children of the class."""
        return [c for c in self.children if c.tag == TAG_TYPEDEF] if self.tag in RECORD_TAGS else []

    @property
    def elements(self):
        """[(name, value)] of an enumeration."""
        raw = self.get(AT_ELEMENT_LIST)
        return [] if raw is None else decode_elements(raw)

    @property
    def array(self):
        """ArrayInfo of an array type."""
        raw = self.get(AT_SUBSCR_DATA)
        if raw is None:
            return None
        subs, element = decode_subscripts(raw)
        return ArrayInfo(subs, element, self.by_number(0x09)[0] if self.by_number(0x09) else None)

    # ---- position
    @property
    def cu(self):
        d = self
        while d.parent is not None:
            d = d.parent
        return d

    def walk(self):
        yield self
        for c in self.children:
            yield from c.walk()


def _skip(d, p, form):
    if form in (FORM_ADDR, FORM_REF, FORM_DATA4):
        return p + 4
    if form == FORM_DATA2:
        return p + 2
    if form == FORM_DATA8:
        return p + 8
    if form == FORM_BLOCK2:
        return p + 2 + struct.unpack_from(">H", d, p)[0]
    if form == FORM_BLOCK4:
        return p + 4 + struct.unpack_from(">I", d, p)[0]
    if form == FORM_STRING:
        return d.index(b"\0", p) + 1
    raise ValueError("form %d" % form)


# ---------------------------------------------------------------------------------------------- the reader

def parse_debug(d, dwarf=None):
    """(the entries of a .debug section in file order, the null entries as [(offset, length)], problems).
    Parents and children are linked: the children of an entry are the entries up to its sibling."""
    dies, nulls, problems = [], [], []
    u16, u32 = struct.Struct(">H").unpack_from, struct.Struct(">I").unpack_from
    stack = []  # (end offset, Die) of the open entries
    i, n = 0, len(d)
    while i + 4 <= n:
        length, = u32(d, i)
        if length < 8:  # a null entry: the padding after the last child of a list, or alignment
            nulls.append((i, length))
            if length < 4:
                problems.append("0x%X: entry of length %d" % (i, length))
            i += max(length, 4)
            continue
        end = i + length
        if end > n:
            problems.append("0x%X: entry runs past the end of the section" % i)
            break
        tag, = u16(d, i + 4)
        attrs = []
        p = i + 6
        while p + 2 <= end:
            at, = u16(d, p)
            p += 2
            form = at & 15
            if form == FORM_STRING:
                k = d.index(b"\0", p)
                attrs.append((at, d[p:k].decode("latin-1")))
                p = k + 1
            elif form == FORM_ADDR or form == FORM_REF or form == FORM_DATA4:
                attrs.append((at, u32(d, p)[0]))
                p += 4
            elif form == FORM_BLOCK2:
                k, = u16(d, p)
                attrs.append((at, d[p + 2:p + 2 + k]))
                p += 2 + k
            elif form == FORM_DATA2:
                attrs.append((at, u16(d, p)[0]))
                p += 2
            elif form == FORM_BLOCK4:
                k, = u32(d, p)
                attrs.append((at, d[p + 4:p + 4 + k]))
                p += 4 + k
            elif form == FORM_DATA8:
                attrs.append((at, d[p:p + 8]))
                p += 8
            else:
                problems.append("0x%X: attribute 0x%04X has form %d; the rest of the entry is unread" % (i, at, form))
                attrs.append((at, d[p:end]))
                p = end
                break
        if p != end:
            problems.append("0x%X: attributes end at 0x%X, the entry at 0x%X" % (i, p, end))
        die = Die(i, length, tag, attrs, dwarf)
        while stack and stack[-1][0] <= i:
            stack.pop()
        if tag == TAG_COMPILE_UNIT:
            stack.clear()
        elif stack:
            die.parent = stack[-1][1]
            die.parent.children.append(die)
        else:
            problems.append("0x%X: %s outside any compile unit" % (i, die.tag_name))
        dies.append(die)
        sib = die.get(AT_SIBLING)
        if sib is not None and sib > end:
            stack.append((sib, die))
        i = end
    if i != n and not (i < n and n - i < 4 and not any(d[i:])):
        problems.append("0x%X: %d bytes of .debug after the last entry" % (i, n - i))
    return dies, nulls, problems


def parse_line(d):
    """([LineUnit] of a .line section, problems). A unit is: length, base address, then (line, column,
    address delta) rows; the row with line 0 closes the unit and holds the size of its code."""
    units, problems = [], []
    off, n = 0, len(d)
    row = struct.Struct(">IHI")
    while off + 8 <= n:
        length, base = struct.unpack_from(">II", d, off)
        if length < 8:
            break
        if off + length > n:
            problems.append(".line 0x%X: unit runs past the end of the section" % off)
            break
        if (length - 8) % 10:
            problems.append(".line 0x%X: %d bytes after the last row" % (off, (length - 8) % 10))
        ents = [((base + delta) & 0xFFFFFFFF, line, col)
                for line, col, delta in row.iter_unpack(d[off + 8:off + 8 + (length - 8) // 10 * 10])]
        units.append(LineUnit(off, length, base, ents))
        off += length
    if any(d[off:]):
        problems.append(".line 0x%X: %d bytes after the last unit" % (off, n - off))
    return units, problems


class Dwarf:
    """The debugging information of an Elf: entries, compile units, line table."""

    def __init__(self, elf):
        if not isinstance(elf, Elf):
            elf = Elf(elf)
        self.elf = elf
        self.relocs = {}       # offset in .debug -> Reloc (objects only)
        self.line_relocs = {}  # offset in .line -> Reloc (objects only)
        if elf.relocatable:
            self.debug, self.relocs = elf.relocated(".debug")
            self.line, self.line_relocs = elf.relocated(".line")
        else:
            self.debug, self.line = elf.section_data(".debug"), elf.section_data(".line")
        self.all, self.nulls, self.problems = parse_debug(self.debug, self)
        self.dies = {d.offset: d for d in self.all}
        self.cus = [d for d in self.all if d.tag == TAG_COMPILE_UNIT]
        self.line_units, lp = parse_line(self.line)
        self.problems += lp
        self._unit_at = {u.offset: u for u in self.line_units}
        self._functions = self._fn_at = self._table = self._starts = None

    # ---- entries
    def die(self, offset):
        return self.dies.get(offset)

    def resolve(self, type_):
        """The entry a Type refers to, or None for a fundamental type (or a dangling reference)."""
        return None if type_ is None or type_.ref is None else self.dies.get(type_.ref)

    def array_dims(self, type_):
        """(the element counts of an array Type outermost first, the Type of its innermost element). MWCC
        writes `T a[12][5]` as an array of 12 whose element is an array of 5. A count is None when a bound
        is not a constant."""
        dims = []
        while type_ is not None and not type_.mods and type_.ref is not None:
            t = self.dies.get(type_.ref)
            if t is None or t.tag != TAG_ARRAY_TYPE:
                break
            a = t.array
            dims += [s.high - s.low + 1 if isinstance(s.high, int) and isinstance(s.low, int) else None
                     for s in a.subscripts]
            type_ = a.element
        return dims, type_

    def type_name(self, type_):
        """A readable spelling of a Type, for listings. No template arguments: MWCC names every
        instantiation by the bare template name (the mangled names of its member functions have them)."""
        if type_ is None:
            return "void"
        if type_.ref is None:
            base = type_.fund_name
        else:
            t = self.dies.get(type_.ref)
            if t is None:
                base = "<0x%X>" % type_.ref
            elif t.tag == TAG_ARRAY_TYPE:
                dims, el = self.array_dims(type_)
                base = self.type_name(el) + "".join("[%s]" % ("?" if n is None else n) for n in dims)
            elif t.tag == TAG_SUBROUTINE_TYPE:
                base = "%s (%s)" % (self.type_name(t.type), ", ".join(self.type_name(p.type) for p in t.params))
            elif t.tag == TAG_PTR_TO_MEMBER_TYPE:
                c = self.dies.get(t.get(AT_CONTAINING_TYPE))
                base = "%s %s::*" % (self.type_name(t.type), c.name if c else "?")
            else:
                base = t.name or "<anonymous %s>" % t.tag_name
        for m in reversed(type_.mods):
            base += " " + MOD_NAMES.get(m, "mod%d" % m) if m in (MOD_CONST, MOD_VOLATILE) else MOD_NAMES.get(m, "?")
        return base

    # ---- functions
    @property
    def functions(self):
        """Every function entry, in file order."""
        if self._functions is None:
            self._functions = [d for d in self.all if d.tag in FUNCTION_TAGS]
        return self._functions

    def function_at(self, addr):
        """The function entry whose code starts at `addr` (linked images; in an object several sections
        start at 0: use reloc_at(f.attr_offset(AT_LOW_PC)) to tell them apart)."""
        if self._fn_at is None:
            self._fn_at = {}
            for f in self.functions:
                if f.low_pc is not None:
                    self._fn_at.setdefault(f.low_pc, f)
        return self._fn_at.get(addr)

    def function_containing(self, addr):
        if self._starts is None:
            fs = sorted((f for f in self.functions if f.low_pc is not None), key=lambda f: f.low_pc)
            self._starts = ([f.low_pc for f in fs], fs)
        k = bisect.bisect_right(self._starts[0], addr) - 1
        if k >= 0 and addr < (self._starts[1][k].high_pc or 0):
            return self._starts[1][k]
        return None

    def functions_named(self, name):
        """Functions whose name, mangled name or Class::name is `name`."""
        out = []
        for f in self.functions:
            if name in (f.name, f.mangled):
                out.append(f)
            elif "::" in name and f.member_of is not None:
                c = self.dies.get(f.member_of)
                if c is not None and "%s::%s" % (c.name, f.name) == name:
                    out.append(f)
        return out

    def reloc_at(self, offset):
        """(Reloc, Symbol) applied at an offset of .debug in a relocatable object, else None."""
        r = self.relocs.get(offset)
        return None if r is None else (r, self.elf.symbols[r.sym])

    def section_of(self, die):
        """The section index holding the code of a function or compile unit of an object, else None."""
        p = die.attr_offset(AT_LOW_PC)
        r = self.reloc_at(p) if p is not None else None
        return None if r is None else r[1].shndx

    def units_by_object(self):
        """[(ObjectFile, [compile unit entry])] of a linked image, for the objects that have debug information,
        in link order. An object's units are consecutive: its source file's first, then the headers that
        emitted code in it and, in a unity build, each source file the first one includes. An object starts at
        the unit named like it whose code address lies in the object's part of .text (an object without code
        starts where the next one does)."""
        objs = self.elf.objects
        text = self.elf.section(".text")
        if text is None or not objs:
            return []
        starts = [min(o.sections[text.index]) if text.index in o.sections else None for o in objs]
        nxt, last = [None] * len(objs), text.addr + text.size
        for k in range(len(objs) - 1, -1, -1):          # the next start at or after each object
            nxt[k] = last
            if starts[k] is not None:
                last = starts[k]
        out, p, n = [], 0, len(self.cus)
        base = [(c.name or "").replace("\\", "/").rsplit("/", 1)[-1].lower() for c in self.cus]
        for k, o in enumerate(objs):
            lo = starts[k] if starts[k] is not None else nxt[k]
            hit = next((i for i in range(p, n) if base[i] == o.name.lower()
                        and lo <= (self.cus[i].low_pc or 0) <= nxt[k]), None)
            if hit is None:
                continue
            if out:
                out[-1][1].extend(self.cus[p:hit])
            out.append((o, []))
            p = hit
        if out:
            out[-1][1].extend(self.cus[p:])
        return out

    # ---- lines
    def line_unit(self, cu):
        """The LineUnit of a compile unit entry (its AT_stmt_list), or None."""
        return self._unit_at.get(cu.get(AT_STMT_LIST))

    def unit_section(self, unit):
        """The section index a LineUnit's addresses are in (objects), else None."""
        r = self.line_relocs.get(unit.offset + 4)
        return None if r is None else self.elf.symbols[r.sym].shndx

    @property
    def orphan_line_units(self):
        """The LineUnits no compile unit points at. MWCC writes one, with no rows, for code it generated
        without any entry: base address, and the closing row's address as the end of the range."""
        owned = {c.get(AT_STMT_LIST) for c in self.cus}
        return [u for u in self.line_units if u.offset not in owned]

    @property
    def line_table(self):
        """Sorted [(address, line)] of the whole image, without the closing rows (linked images)."""
        if self._table is None:
            self._table = sorted((a, ln) for u in self.line_units for a, ln, _ in u.entries if ln)
        return self._table

    def lines_in(self, lo, hi):
        """[(address, line)] with lo <= address < hi."""
        t = self.line_table
        k = bisect.bisect_left(t, (lo, 0))
        out = []
        while k < len(t) and t[k][0] < hi:
            out.append(t[k])
            k += 1
        return out

    # ---- completeness
    def audit(self):
        """What this reader could not account for. Every list is empty for a file it reads completely.
            problems         structural trouble met while parsing
            unknown_tags     tag numbers without a name here            {tag: count}
            unknown_attrs    attribute numbers without a name here      {number: count}
            unknown_codes    known numbers in a form no decoder expects {code: count}
            unknown_ops      location operations outside DWARF 1's seven {op: count}
            undecoded        entries whose decoded view raised          [(offset, what)]
            dangling_refs    references to offsets that are no entry    [(offset, code, target)]
            unowned_lines    .line units with rows that no compile unit points at [offset]
                             (units without rows are not trouble: see `orphan_line_units`)
            bytes            (bytes of .debug covered by entries and nulls, size), same for .line"""
        known_codes = {v for k, v in globals().items() if k.startswith("AT_") and isinstance(v, int)}
        tags, attrs, codes, ops = Counter(), Counter(), Counter(), Counter()
        undecoded, dangling = [], []
        for d in self.all:
            if d.tag not in TAG_NAMES:
                tags[d.tag] += 1
            for at, v in d.attrs:
                if at >> 4 not in ATTR_NAMES:
                    attrs[at >> 4] += 1
                elif at not in known_codes:
                    codes[at] += 1
                if at & 15 == FORM_REF and at != AT_SIBLING and v not in self.dies:
                    dangling.append((d.offset, at, v))
                if at == AT_LOCATION:
                    for op, _ in decode_location(v).ops:
                        if op not in OP_NAMES:
                            ops[op] += 1
            try:
                t = d.type
                if t is not None and t.ref is not None and t.ref not in self.dies:
                    dangling.append((d.offset, 0, t.ref))
                if t is not None and any(m not in MOD_NAMES for m in t.mods):
                    undecoded.append((d.offset, "type modifier"))
                if t is not None and t.fund is not None and t.fund not in FUND_NAMES:
                    undecoded.append((d.offset, "fundamental type 0x%04X" % t.fund))
                d.elements
                a = d.array
                if a is not None and a.element is None:
                    undecoded.append((d.offset, "array without an element type"))
                if d.has(AT_MW_DWARF2_LOCATION) and d.register_pair is None:
                    undecoded.append((d.offset, "DWARF 2 location"))
            except (ValueError, struct.error, IndexError) as ex:
                undecoded.append((d.offset, repr(ex)))
        owned = {c.get(AT_STMT_LIST) for c in self.cus}
        covered = sum(d.length for d in self.all) + sum(max(n, 4) for _, n in self.nulls)
        return {
            "problems": list(self.problems), "unknown_tags": dict(tags), "unknown_attrs": dict(attrs),
            "unknown_codes": dict(codes), "unknown_ops": dict(ops), "undecoded": undecoded,
            "dangling_refs": dangling,
            "unowned_lines": [u.offset for u in self.line_units
                              if u.offset not in owned and any(ln for _, ln, _ in u.entries)],
            "bytes": {".debug": (covered, len(self.debug)),
                      ".line": (sum(u.length for u in self.line_units), len(self.line))},
        }

    def audit_clean(self):
        """True when audit() found nothing (trailing alignment bytes of a section aside)."""
        a = self.audit()
        gaps = [size - got for got, size in a["bytes"].values()]
        return not any(v for k, v in a.items() if k != "bytes") and all(0 <= g < 4 for g in gaps)


# ---------------------------------------------------------------------------------------------- listings

def format_value(dw, at, v):
    name = ATTR_NAMES.get(at >> 4, "at_0x%X" % (at >> 4))
    if at in TYPE_ATTRS:
        t = decode_type([(at, v)])
        return "%s = %s" % (name, dw.type_name(t))
    if at == AT_LOCATION:
        loc = decode_location(v)
        if loc.kind == "reg":
            return "location = %s" % register_name(loc.value)
        if loc.kind == "stack":
            return "location = %s%+#x" % (register_name(loc.base), loc.value)
        if loc.kind in ("addr", "offset"):
            return "location = %s 0x%X" % (loc.kind, loc.value)
        return "location = %s" % v.hex()
    if at & 15 == FORM_REF:
        t = dw.dies.get(v)
        return "%s = 0x%X%s" % (name, v, " <%s %s>" % (t.tag_name, t.name or "") if t and at != AT_SIBLING else "")
    if at & 15 == FORM_ADDR:
        return "%s = 0x%08X" % (name, v)
    if at == AT_ELEMENT_LIST:
        return "element_list = {%s}" % ", ".join("%s = %d" % e for e in decode_elements(v))
    if at == AT_LANGUAGE:
        return "language = %s" % LANGUAGE_NAMES.get(v, v)
    if isinstance(v, bytes):
        return "%s = %s" % (name, v.hex())
    return "%s = %s" % (name, v if not isinstance(v, str) or v else '""')


def format_die(dw, d, depth=0, recurse=True):
    out = ["%s0x%06X %s  %s" % ("  " * depth, d.offset, d.tag_name,
                                " | ".join(format_value(dw, at, v) for at, v in d.attrs if at != AT_SIBLING))]
    if recurse:
        for c in d.children:
            out += format_die(dw, c, depth + 1)
    return out


def describe_function(dw, f):
    """Everything the ELF says about one function, as lines of text."""
    elf = dw.elf
    out = format_die(dw, f)
    out.append("  compile unit: %s" % f.cu.name)
    if f.member_of is not None:
        c = dw.dies.get(f.member_of)
        out.append("  member of: %s %s" % (c.tag_name if c else "?", c.name if c else "?"))
    if f.returns_in_memory:
        out.append("  returns a class by value (hidden pointer)")
    for r in f.global_refs:
        g = dw.dies.get(r)
        out.append("  refers to: %s%s" % (g.name if g else "0x%X" % r,
                                           " (static)" if g is not None and g.is_static else ""))
    lo, hi = f.low_pc, f.high_pc
    if lo is not None and not elf.relocatable:
        for s in elf.symbols:
            if s.value == lo and s.type == STT_FUNC:
                out.append("  symbol: %s  size 0x%X  %s" % (s.name, s.size, ("local", "global", "weak")[s.bind]
                                                           if s.bind < 3 else s.bind))
        lines = dw.lines_in(lo, hi)
        out.append("  lines: " + " ".join("%X:%d" % (a - lo, ln) for a, ln in lines))
    return out


def main(argv):
    """argv: [program, ELF, command, argument]."""
    if len(argv) < 3 or argv[2] not in ("audit", "fn", "die", "cus") or (argv[2] in ("fn", "die") and len(argv) < 4):
        sys.exit(__doc__)
    cmd, args = argv[2], argv[3:]
    try:
        dw = Dwarf(Elf(argv[1]))
    except (OSError, ValueError) as ex:
        sys.exit(str(ex))
    if cmd == "audit":
        a = dw.audit()
        for k, v in a.items():
            print("%-14s %s" % (k, v if k == "bytes" or not v or len(repr(v)) < 2000 else "%d entries, first %r" % (len(v), list(v)[:5])))
        tags = Counter(d.tag_name for d in dw.all)
        attrs = Counter("%s/%s" % (ATTR_NAMES.get(at >> 4, hex(at >> 4)), FORM_NAMES.get(at & 15, at & 15))
                        for d in dw.all for at, _ in d.attrs)
        print("\n%d entries, %d null entries, %d compile units, %d line units, %d line rows" % (
            len(dw.all), len(dw.nulls), len(dw.cus), len(dw.line_units), sum(len(u.entries) for u in dw.line_units)))
        for name, n in sorted(tags.items(), key=lambda kv: -kv[1]):
            print("  %-24s %d" % (name, n))
        print()
        for name, n in sorted(attrs.items(), key=lambda kv: -kv[1]):
            print("  %-30s %d" % (name, n))
        print("\nclean" if dw.audit_clean() else "\nNOT clean")
        return 0 if dw.audit_clean() else 1
    if cmd == "cus":
        for c in dw.cus:
            print("%08X-%08X %5d children  %s" % (c.low_pc or 0, c.high_pc or 0, len(c.children), c.name))
        return 0
    if cmd == "die":
        d = dw.dies.get(int(args[0], 16))
        if d is None:
            sys.exit("no entry at that offset")
        print("\n".join(format_die(dw, d)))
        return 0
    key = args[0]
    try:
        f = dw.function_containing(int(key, 16))
        fs = [f] if f else []
    except ValueError:
        fs = dw.functions_named(key)
    if not fs:
        sys.exit("no function %s in the DWARF" % key)
    for f in fs:
        print("\n".join(describe_function(dw, f)))
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
