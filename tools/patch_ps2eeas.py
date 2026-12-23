#!/usr/bin/env python3

###
# Makes the assembler the PS2 game code was built with from the one in the compiler package.
#
# The R5900 needs short loops padded with nops. SN's ps2eeas 1.9.25.758 pads a loop to one instruction more than the
# version that built the game, which we do not have. That limit is a single byte of the program.
#
# Usage:
#   python3 tools/patch_ps2eeas.py Ps2EeAs.exe Ps2EeAs-loop5.exe
###

import argparse
import hashlib
import sys
from pathlib import Path

SHA256 = "cb5adda955e64626564212ef7e0c1434708c4e1ef423344a92ec8033306ed3aa"
OFFSET, OLD, NEW = 0x4DEB, 6, 5


def main() -> None:
    parser = argparse.ArgumentParser(description="Patches the short loop limit of ps2eeas")
    parser.add_argument("input", type=Path, help="Ps2EeAs.exe of the compiler package")
    parser.add_argument("output", type=Path, help="patched copy")
    args = parser.parse_args()

    data = bytearray(args.input.read_bytes())
    if hashlib.sha256(data).hexdigest() != SHA256 or data[OFFSET] != OLD:
        sys.exit(f"{args.input} is not ps2eeas 1.9.25.758")
    data[OFFSET] = NEW
    args.output.write_bytes(data)


if __name__ == "__main__":
    main()
