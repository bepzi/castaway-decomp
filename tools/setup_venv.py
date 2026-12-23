#!/usr/bin/env python3

###
# Creates a virtual environment with the packages of a requirements file, unless it is there already
#
# Usage:
#   python3 tools/setup_venv.py tools/requirements-ps2.txt build/splat_venv
###

import argparse
import os
import subprocess
import sys
from pathlib import Path


def venv_python(venv: Path) -> Path:
    return venv / ("Scripts/python.exe" if os.name == "nt" else "bin/python")


def venv_stamp(venv: Path) -> Path:
    """The file that says what is installed. It is written last, so an interrupted setup starts over."""
    return venv / "installed.txt"


def setup_venv(requirements: Path, venv: Path) -> None:
    python = venv_python(venv)
    stamp = venv_stamp(venv)
    wanted = f"# {sys.implementation.cache_tag}\n{requirements.read_text(encoding='utf-8')}"
    if python.is_file() and stamp.is_file() and stamp.read_text(encoding="utf-8") == wanted:
        return

    print(f"Installing {requirements} into {venv}", flush=True)
    pip_install = [python, "-m", "pip", "install", "--quiet", "--disable-pip-version-check", "-r", requirements]
    try:
        subprocess.run([sys.executable, "-m", "venv", "--clear", venv], check=True)
        subprocess.run(pip_install, check=True)
    except subprocess.CalledProcessError:
        sys.exit(f"Could not set up {venv}")
    stamp.write_text(wanted, encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("requirements", type=Path)
    parser.add_argument("venv", type=Path)
    args = parser.parse_args()
    setup_venv(args.requirements, args.venv)


if __name__ == "__main__":
    main()
