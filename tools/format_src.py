#!/usr/bin/env python3
"""Format src/ with clang-format (src/.clang-format), skipping src/.clang-format-ignore.

    python3 tools/format_src.py                 format every file changed since the last run
    python3 tools/format_src.py --all           format every file
    python3 tools/format_src.py --check         list files that are not formatted; exit 1 if any
    python3 tools/format_src.py --stamp FILE    (the build's pre-compile step) format, then touch FILE

configure.py runs this before every compile, so `ninja` leaves src/ formatted.

Without clang-format on PATH the step prints a warning and does nothing (the build goes on).
"""
import argparse
import fnmatch
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
EXTS = (".c", ".cpp", ".h", ".hpp", ".inl")
STATE = ROOT / "build" / "clang-format.last"  # mtime = the last completed run


def ignore_patterns():
    p = SRC / ".clang-format-ignore"
    out = []
    for line in p.read_text().splitlines() if p.exists() else []:
        line = line.strip()
        if line and not line.startswith("#"):
            out.append(line)
    return out


def files():
    pats = ignore_patterns()
    out = []
    for dirpath, dirnames, filenames in os.walk(SRC):
        rel_dir = os.path.relpath(dirpath, SRC)
        rel_dir = "" if rel_dir == "." else rel_dir + "/"
        dirnames[:] = [d for d in dirnames if not any(fnmatch.fnmatch(rel_dir + d + "/x", p) for p in pats)]
        for f in filenames:
            rel = rel_dir + f
            if f.endswith(EXTS) and not any(fnmatch.fnmatch(rel, p) for p in pats):
                out.append(SRC / rel)
    return sorted(out)


def run(exe, batch, check):
    args = [exe, "--style=file", "--dry-run", "-Werror"] if check else [exe, "--style=file", "-i"]
    r = subprocess.run(args + [str(p) for p in batch], cwd=ROOT, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--stamp")
    a = ap.parse_args()

    exe = shutil.which("clang-format")
    if not exe:
        print("format_src: clang-format not found on PATH; src/ was not formatted", file=sys.stderr)
        if a.stamp:
            Path(a.stamp).touch()
        sys.exit(1 if a.check else 0)

    todo = files()
    if not (a.all or a.check) and STATE.exists():
        since = STATE.stat().st_mtime
        todo = [p for p in todo if p.stat().st_mtime > since or (SRC / ".clang-format").stat().st_mtime > since]
    batches = [todo[k:k + 64] for k in range(0, len(todo), 64)]
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        results = list(ex.map(lambda b: run(exe, b, a.check), batches))
    bad = [out for code, out in results if code != 0]
    if a.check:
        names = sorted({l.split(":", 1)[0] for out in bad for l in out.splitlines() if ": error:" in l})
        for n in names:
            print(os.path.relpath(n, ROOT))
        sys.exit(1 if names else 0)
    if bad:
        sys.stderr.write("".join(bad))
        sys.exit(1)
    STATE.parent.mkdir(parents=True, exist_ok=True)
    STATE.touch()
    if a.stamp:
        Path(a.stamp).touch()


if __name__ == "__main__":
    main()
