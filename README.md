The Sims 2: Castaway
=============

A complete decompilation of The Sims 2: Castaway for the Wii and PlayStation 2.

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Supported versions:

- `R42E69`: Wii, North America, NTSC
- `R42P69`: Wii, Europe, PAL
- `SLUS-21664`: PS2, NTSC-U
- `SLES-54903`: PS2, PAL

Current Status
============

Decompilation is finished: we are **100% matched and linked for all game and engine code**, for both Wii releases of the game and both PS2 releases. We are deliberately not decompiling any Wii-specific or PS2-specific library code like Nintendo's RVL SDK, or libc, or Sony's libraries. (We declare stub headers for these libraries to allow the compilers to build the code, and our progress totals leave this code out.)

The goal now is to clean up the code and make it as idiomatic as possible, to faithfully recreate the codebase as it likely existed during the game's development. That means defining missing constants, enums, inline functions, and macros, as well as platform-specific `#ifdef`s to handle the fact that this game released on multiple platforms and in multiple regions.

Background
============

This decompilation project was largely possible (and interesting to work on) because the official Wii releases of The Sims 2: Castaway contain an executable with DWARF1 debug information, plus build log files, which tells us more or less what the file and folder structure of the game was, plus the names of most functions, types, member variables, some assets, and local variables. (The information from the game disc is not kept in this repo.) The PS2 build is stripped but still a useful reference for how some functions were inlined and implemented compared to the assembly from `mwcc`.

Most of the decompilation work was done by AI. At first I was excited by rapid progress and only wanted to see if a full decompilation was possible, so I didn't care much for code quality. Once I reached 100% matched and started working towards 100% linked, I started to care more about not allowing the AI to vomit out lazy code that "matched" but was obviously not how a real programmer would have written it. I've attempted to clean up the codebase as much as possible, but there's probably still places where the decompiled code looks like slop. ([The README of the Need For Speed: Most Wanted decomp project](https://github.com/dbalatoni13/nfsmw#say-no-to-slop) is partly what convinced to take this project more seriously. If I were starting over, I would have emphasized code quality from the beginning and taken it slower, reviewing each change more carefully.)

Dependencies
============

Windows
--------

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

macOS
------

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Linux
------

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Building
========

- Clone the repository:

  ```sh
  git clone https://github.com/bepzi/castaway-decomp.git
  ```

- Copy your game's disc image to `orig/R42E69` or `orig/R42P69`.
  - Supported formats: ISO (GCM), RVZ, WIA, WBFS, CISO, NFS, GCZ, TGC
  - After the initial build, the disc image can be deleted to save space.

- Configure:

  ```sh
  python configure.py
  ```

  To use a version other than `R42E69` (USA), specify it with `--version`.

- Build:

  ```sh
  ninja
  ```

Diffing
=======

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](assets/objdiff.png)

Additional code sources
=======

| Material | Where | Origin |
|---|---|---|
| EASTL and EABase | `src/common/Eastl/1.03.00/` | Electronic Arts' public release, as published at [paulhodge/EASTL](https://github.com/paulhodge/EASTL), then changed to correspond to version 1.03.00 as the game uses it |
| Revolution SDK declarations | `include/rvl/` | [open_rvl](https://github.com/kiwi515/open_rvl) by kiwi515 and contributors, a decompilation of Nintendo's Revolution SDK, then changed to correspond to the SDK the game uses and cut down to what the game's code uses |
| C library declarations | `include/libc/` | Declarations for the CodeWarrior C library that the game's code uses, also from [open_rvl](https://github.com/kiwi515/open_rvl), moved into the directory layout the game's debugging information gives |
