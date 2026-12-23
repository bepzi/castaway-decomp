#!/usr/bin/env python3

###
# Transforms the .d files of EE-GCC, which runs in a folder of the source tree: makes the paths relative to the project
#
# Usage:
#   python3 tools/transform_gcc_dep.py D_FILE WORKING_DIR
###

import argparse
from functools import lru_cache
import os
from pathlib import Path


@lru_cache(maxsize=None)
def names_on_disk(folder: Path) -> dict:
    return {entry.name.lower(): entry.name for entry in folder.iterdir()}


def path_on_disk(path: str) -> str:
    """The compiler finds files like Windows does, whatever the case of their names."""
    found = Path()
    for part in Path(path).parts:
        if not (found / part).exists():
            part = names_on_disk(found).get(part.lower(), part)
        found /= part
    return found.as_posix()


def main() -> None:
    parser = argparse.ArgumentParser(description="Makes the paths in a .d file relative to the project")
    parser.add_argument("d_file", type=Path, help="Dependency file, changed in place")
    parser.add_argument("working_dir", help="Folder the compiler ran in")
    args = parser.parse_args()

    target, *paths = args.d_file.read_text(encoding="utf-8").replace("\\\n", " ").split()
    paths = sorted({path_on_disk(os.path.normpath(os.path.join(args.working_dir, path))) for path in paths})
    args.d_file.write_text(" \\\n  ".join([target, *paths]) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
