#!/usr/bin/env python3

###
# Makes the compiler and the assembler the PS2 game code was built with from the ones in the compiler package.
#
# The game was built with a later release of SN's tools than the package has, and that release is not available. It
# behaves differently in two places, each a single byte of the program:
#
#   cc1plus.exe  When constants are moved out of a loop, 1.36 lets a narrower constant share the register of a wider
#                one with the same value. The game's compiler keeps constants of different widths apart.
#   Ps2EeAs.exe  The R5900 needs short loops padded with nops. 1.9.25.758 pads a loop to one instruction more than the
#                game's assembler.
#
# Usage:
#   python3 tools/patch_sn_tools.py cc1plus.exe patched/cc1plus.exe
###

import argparse
import hashlib
import sys
from pathlib import Path

# SHA-256 of the original: (name, offset, old byte, new byte)
PATCHES = {
    "78a0df900a396098986cbc97a8d3eab6dbbc587a343d4dbd22929a4112c003fb": ("cc1plus 2.95.3 1.36", 0x13B275, 0x01, 0xFF),
    "cb5adda955e64626564212ef7e0c1434708c4e1ef423344a92ec8033306ed3aa": ("ps2eeas 1.9.25.758", 0x4DEB, 6, 5),
}


def main() -> None:
    parser = argparse.ArgumentParser(description="Patches SN's compiler and assembler")
    parser.add_argument("input", type=Path, help="cc1plus.exe or Ps2EeAs.exe of the compiler package")
    parser.add_argument("output", type=Path, help="patched copy")
    args = parser.parse_args()

    data = bytearray(args.input.read_bytes())
    patch = PATCHES.get(hashlib.sha256(data).hexdigest())
    if patch is None:
        sys.exit(f"{args.input} is not one of: {', '.join(name for name, *_ in PATCHES.values())}")
    _, offset, old, new = patch
    assert data[offset] == old
    data[offset] = new
    args.output.write_bytes(data)


if __name__ == "__main__":
    main()
