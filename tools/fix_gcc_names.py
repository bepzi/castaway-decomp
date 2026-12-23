#!/usr/bin/env python3

###
# Replaces the random characters in names made by EE-GCC, so that every build of a file has the same names
#
# Usage:
#   python3 tools/fix_gcc_names.py OBJECT
###

import argparse
from pathlib import Path
import re

# The names of unnamed namespaces and of static initialisation functions end with the source file and six characters
# that depend on the file's inode and modification time.
RANDOM_NAME = re.compile(rb"(_GLOBAL_\$[NID]\$[\w$]+?\.cpp)[0-9A-Za-z]{6}")
FIXED_CHARACTERS = b"aaaaaa"


def main() -> None:
    parser = argparse.ArgumentParser(description="Makes the names in an object file the same in every build")
    parser.add_argument("object", type=Path, help="Object file, changed in place")
    args = parser.parse_args()

    data = args.object.read_bytes()
    args.object.write_bytes(RANDOM_NAME.sub(rb"\1" + FIXED_CHARACTERS, data))


if __name__ == "__main__":
    main()
