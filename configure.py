#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    Platform,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "R42E69",  # 0: US, Wii
    "R42P69",  # 1: Europe, Wii
    "SLUS-21664",  # 2: US, PlayStation 2
    "SLES-54903",  # 3: Europe, PlayStation 2
]
PS2_EXECUTABLES = {"SLUS-21664": "SLUS_216.64", "SLES-54903": "SLES_549.03"}
VERSION_DEFINES = {
    "R42E69": "VERSION_NA",
    "R42P69": "VERSION_EU",
    "SLUS-21664": "VERSION_NA",
    "SLES-54903": "VERSION_EU",
}

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--splat-python",
    metavar="BINARY",
    type=Path,
    help="path to a Python that has splat, for the PS2 version (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)
PS2 = config.version in PS2_EXECUTABLES

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

if PS2:
    # Split with splat, built with SN's ee-gcc 2.95.3 and GNU binutils.
    config.platform = Platform.PS2
    config.output_name = PS2_EXECUTABLES[config.version]
    config.splat_python = args.splat_python
    config.binutils_tag = "2.45"
    config.compilers_tag = "ee-gcc2.95.3-136"
    config.ps2ld_tag = "d74f6fe08d24e7cf0df48cb570d85ad04db167c5"
    config.asflags = [
        "-no-pad-sections",
        "-EL",
        "-march=r5900",
        "-mabi=eabi",
        "-G0",
        "-I include/ps2",
    ]
    config.ldflags = ["-strip-unused-data"]

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# clang-format src/ (EASTL's style, src/.clang-format) before every compile. The step runs on every
# build (its input `format-always` never exists) and formats only files changed since the last
# run; formatting is whitespace-only, so the objects are unchanged. See tools/format_src.py.
config.custom_build_rules = [
    {
        "name": "format_src",
        "command": f"{sys.executable} tools/format_src.py --stamp $out",
        "description": "FORMAT src/",
    },
]
config.custom_build_steps = {
    "pre-compile": [
        {"rule": "phony", "outputs": "format-always"},  # no inputs and no such file: always dirty
        {
            "rule": "format_src",
            "outputs": "build/format_src.stamp",
            "implicit": "format-always",
        },
    ],
}

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Compiles the forms that only reproduce the disc's bytes: the originals' line numbers and build time, optimiser
# pragmas, statements without effect. Without the define the sources compile as ordinary code.
cflags_base.append("-DFORCE_WII_MATCH")

# EA code: SKU1_Code (game, engine, base, EASTL) as listed in the ELF's DWARF
# paths (C:\BuildAgent\cm4-build631-TSC6\cmbuild\SKU1_Code\src\...).
# Most of it is compiled as "unity" files that #include the real .cpp files;
# the unity file is the link unit, and its members are listed in DWARF order.
# Measured ABI facts that must stay true for whatever flags land here:
#   - hardware FP (57,581 FP instructions, 20,284 `lfs`; no soft-float helpers)
#   - small data ON (.sdata 12.7 KiB, .sdata2 12.5 KiB, 73 r2-relative refs):
#     do NOT add `-sdata 0`/`-sdata2 0`
#   - string pooling is per-TU (`-str reuse`)
#   - C++ exceptions only in a minority of TUs (.extab 0x1c0): enable
#     `-Cpp_exceptions on` per object, not in base
cflags_ea = [
    # Wii-line compilers deprecate -multibyte in favour of -enc SJIS.
    *[{"-multibyte": "-enc SJIS", "-inline auto": "-inline off"}.get(f, f) for f in cflags_base],
    # -inline off here; EaLib adds each area's inline mode (EA_INLINE_FLAGS).
    # No -use_lmw_stmw: no EA object in the retail DOL uses stmw/lmw; register
    # saves go through _savegpr_NN/_restgpr_NN (e.g. vector::DoInsertValue).
    # Strings: plain `-str reuse` from cflags_base. Retail keeps each string
    # literal as its own local object in .data ("@15242" = "EASTL vector" in
    # game_statemachine_unity); pool/readonly would merge them into
    # @stringBase0 in .rodata and every string reference would mismatch.
    "-fp_contract off",
    "-D_IEEE_LIBM",
    f"-D{VERSION_DEFINES[config.version]}",  # VERSION_NA or VERSION_EU
    "-DEA_PLATFORM_REVOLUTION",
    "-i src",  # unity files include members by their EA-relative path
    "-ir src/target",
    # EASTL in EA's own tree (src/common/Eastl/1.03.00/include/{EASTL,EABase}),
    # so code includes <EASTL/vector.h> exactly as EA's did.
    # Not -ir: EASTL/string.h would shadow <string.h>.
    "-i src/common/Eastl/1.03.00/include",
    # The declarations EA code uses from the console's libraries (<revolution/...>, <types.h>) and from the
    # C library (<string.h>, <cmath>, ...; -ir: its headers include internal/ ones by bare name).
    "-i include/rvl",
    "-ir include/libc",
    # EASTL configuration, matched against the retail symbols:
    #   iterator tags are eastl::*_iterator_tag, not std:: (170 symbols)
    "-DEASTL_STD_ITERATOR_CATEGORY_ENABLED=0",
    #   eastl::allocator::allocate passes "EASTL", __FILE__ and __LINE__ to
    #   operator new[] (retail: "allocator.h", lines 209/229) while names are
    #   off, i.e. a release build with debug params forced to level 2. Every
    #   unit using it keeps orphaned "allocator.h" literals in .data.
    "-DEASTL_DEBUGPARAMS_LEVEL=2",
    # Debug info, as retail (its ELF carries DWARF for every EA object). With `-sym on` mwcc
    # gives each source file its own .text section, created when the file's first function is
    # emitted: a unit's code, then one block per header or unity member file in order of first
    # use. Retail's DWARF compile units show exactly that layout (each file once per object), and
    # it places weak copies and a unity unit's __sinit where retail has them. Codegen is
    # unchanged (recipes R-DATA-17).
    "-sym on",
]

# Apt (EA's Flash/UI player) was built in a separate tree
# (C:\dev\Tsc5\src\target\external\apt\...) and linked as a library, so it may
# use a different compiler/flags than SKU1_Code. Same flags (`-sym on` included).
cflags_apt = [*cflags_ea]

def include_tree(root: str) -> List[str]:  # mwcc's -ir
    dirs = [Path(root), *sorted(p for p in Path(root).rglob("*") if p.is_dir())]
    return [f"-I {d.as_posix()}" for d in dirs]


if PS2:
    cflags_ps2 = [
        "-g",
        "-G0",
        "-ffast-math",
        "-fno-exceptions",
        "-fno-rtti",
        "-nostdinc",
        "-I src",
        "-I src/common/Eastl/1.03.00/include",
        "-I include/ps2",
        f"-DBUILD_VERSION={version_num}",
        f"-D{VERSION_DEFINES[config.version]}",
        "-DNDEBUG=1",
        "-DEA_PLATFORM_PS2",
        "-DFORCE_PS2_MATCH",
        "-D_IEEE_LIBM",
        "-DEASTL_STD_ITERATOR_CATEGORY_ENABLED=0",
        "-DEASTL_DEBUGPARAMS_LEVEL=2",
    ]
    cflags_ea = ["-O3", "-mmad", "-fshort-double", "-fshort-wchar", "-fno-builtin", *cflags_ps2]
    cflags_apt = ["-O2", "-mvu0-use-vf0-vf31", *cflags_ps2]

# mwld version; also the default `mw_version` for every object that does not
# override it: `GC/3.0a5.2`, the compiler of EA's code.
config.linker_version = "GC/3.0a5.2"
# What Clang needs to read the sources as mwcc does (compile_commands.json: editors, tools/rewrite.py,
# tools/audit.py): the macros mwcc predefines for this target, and its `__declspec` and `asm` extensions.
config.extra_clang_flags = [
    "-D__MWERKS__=0x4199",
    "-D__PPCGEKKO__",
    "-D__PPCBROADWAY__",
    "-D__fabs=__builtin_fabs",
    "-D__builtin_va_info(ap)=((void)0)",
    "-D__option(x)=__option_##x",  # mwcc's `#if __option(RTTI)`: off unless named here
    "-D__option_wchar_type=1",
    "-fgnuc-version=0",  # no __GNUC__ or __clang__: EABase would take those branches
    "-U__clang__",
    "-fdeclspec",
    "-fms-extensions",
]

# EA compiler: GC/3.0a5.2 (same as the RVL SDK), confirmed by matching
# game_statemachine_unity. Every Wii/1.x build (1.0RC1..1.7) schedules
# differently (AddToSecondsBeforeNextState's store order, the StateMachine
# ctor's vptr store, vector::push_back and the EASTL copy helpers);
# GC/3.0a5.2 matches all of them and loses nothing Wii/1.0 matched.
# (GC/3.0a3..3.0a5 produce identical code for this object.)
EA_MW_VERSION = "GC/3.0a5.2"

if PS2:
    config.linker_version = EA_MW_VERSION = "ee-gcc2.95.3-136"
    config.clang_target = "mips64el-ps2-none-eabi"
    config.extra_clang_flags = []


# EA code. `subsystem` is both the lib name and its progress category; every
# EA object also counts toward "ea" and its top-level area (game/engine/...).
# Inline mode per EA area, applied to every unit of the area (cflags_ea itself
# passes -inline off). Each was measured on whole units against retail:
#   game:   off. Even trivial inline functions are separate weak functions that
#           are called (EVec3::EVec3(float, float, float) from the static
#           initializers, placement new with 298 callers).
#   engine: auto ("on,auto"), like base. Retail inlines ordinary .cpp functions whose
#           out-of-line copies are global, not weak (an `inline` function would be weak):
#           ~EResource into every resource destructor, EController::GetFilterMask,
#           EDL::operator new, EResourceManager::MakeSpace. Plain "-inline on" for the
#           area loses 58 matches. The effects units are neutral either way, so the
#           whole area shares one setting (2026-11-13).
#   base, EASTL: auto (must be written "on,auto": a bare "-inline auto" after
#           cflags_ea's -inline off leaves inlining disabled). Retail inlines
#           ordinary functions defined earlier in the unit: ESemaphore::Create
#           into ESleep::ESleep, Vsnprintf into Printf, MainHeap and
#           EAHeap::Free into operator delete.
# A unit that differs gets extra_cflags on its Object.
EA_INLINE_FLAGS = {
    "game": [],
    "engine": ["-inline on,auto"],
    "base": ["-inline on,auto"],
    "eastl": ["-inline on,auto"],
}


PS2_WORKING_DIR = {
    "game": "src/target/game",
    "engine": "src/common/engine",
    "base": "src/common/base",
    "eastl": "src/common/Eastl/1.03.00/source",
}
PS2_INCLUDE_DIRS = {
    "game": ["../..", "../../common/EASTL/1.03.00/include", "../../../include/ps2"],
    "engine": ["../..", "../../common/EASTL/1.03.00/include", "../../../include/ps2"],
    "base": ["../..", "../EASTL/1.03.00/include", "../../../include/ps2"],
    "eastl": ["../Include", "../../../../../include/ps2/g++", "../../../../../include/ps2"],
}


def EaLib(lib_name: str, subsystem: str, objects: List[Object]) -> Dict[str, Any]:
    area = subsystem.split("_")[0]
    categories = ["ea", area]
    if subsystem != area:
        categories.append(subsystem)
    return {
        "lib": lib_name,
        "mw_version": EA_MW_VERSION,
        "cflags": cflags_ea if PS2 else [*cflags_ea, *EA_INLINE_FLAGS[area]],
        "sn_as": PS2,
        "working_dir": PS2_WORKING_DIR[area] if PS2 else None,
        "include_dirs": PS2_INCLUDE_DIRS[area] if PS2 else None,
        "progress_category": categories,
        "objects": objects,
    }


def AptLib(objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": "Apt",
        "mw_version": EA_MW_VERSION,
        "cflags": cflags_apt,
        "progress_category": ["ea", "apt"],
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


# The units with no Object below (the console's libraries, the C library and runtime, the debugger) are not part
# of this project: the link takes their code from the disc, split by dtk.
config.warn_missing_config = False
config.warn_missing_source = False
# config.libs is generated by tools/gen_libs.py from splits.txt (one Object per
# link unit, in link order) and the ELF's DWARF (EA unity members), after it
# checks that splits.txt, units.json, symbols.txt and the DWARF agree. Re-run it
# to rebuild the list; it only replaces the block between the @@ markers, and
# writes every object as NonMatching.
# @@BEGIN GENERATED LIBS (tools/gen_libs.py)
config.libs = [
    # ---------------------------------------------------- EA: game
    EaLib("game_animation", "game_animation", [
        Object(Matching, "target/game/animation/game_animation_unity.cpp"),  # unity: 24 files
    ]),
    EaLib("game_cas", "game_cas", [
        Object(Matching, "target/game/cas/game_cas_unity.cpp"),  # unity: 21 files
    ]),
    EaLib("game_interactor", "game_interactor", [
        Object(Matching, "target/game/interactor/game_interactor_unity.cpp"),  # unity: 19 files
    ]),
    EaLib("game_level", "game_level", [
        Object(Matching, "target/game/level/game_level_unity.cpp"),  # unity: 23 files
    ]),
    EaLib("game_simulator", "game_simulator", [
        Object(Matching, "target/game/simulator/core/syncaudio.cpp"),
        Object(Matching, "target/game/simulator/core/bomb.cpp"),
        Object(Matching, "target/game/simulator/objectdata/objectdatafactory.cpp"),
        Object(Matching, "target/game/simulator/core/game_simulator_core2_unity.cpp"),  # unity: 35 files
        Object(Matching, "target/game/simulator/core/game_simulator_core_unity.cpp"),  # unity: 51 files
        Object(Matching, "target/game/simulator/objectdata/game_simulator_objectdata_unity.cpp"),  # unity: 6 files
        Object(Matching, "target/game/simulator/utility/game_simulator_utility_unity.cpp"),  # unity: 13 files
    ]),
    EaLib("game_statemachine", "game_statemachine", [
        Object(Matching, "target/game/statemachine/game_statemachine_unity.cpp"),  # unity: 13 files
    ]),
    EaLib("game_ui", "game_ui", [
        Object(Matching, "target/game/ui/core/game_ui_core_unity.cpp"),  # unity: 17 files
        Object(Matching, "target/game/ui/targets/game_ui_targets_cas_unity.cpp"),  # unity: 5 files
        Object(Matching, "target/game/ui/targets/game_ui_targets_s2c_unity.cpp"),  # unity: 18 files
        Object(Matching, "target/game/ui/targets/game_ui_targets_tsc5_unity.cpp"),  # unity: 22 files
        Object(Matching, "target/game/ui/targets/game_ui_targets_tsc6_unity.cpp"),  # unity: 13 files
    ]),
    EaLib("game_app", "game_app", [
        Object(Matching, "target/game/game_misc_unity.cpp"),  # unity: 8 files
        Object(Matching, "target/game/game_unity.cpp"),  # unity: 54 files
        Object(Matching, "target/game/Wii/game_wii_unity.cpp"),  # unity: 2 files
        Object(Matching, "target/game/weather/weather_unity.cpp"),  # unity: 2 files
    ]),
    # -------------------------------------------------- EA: engine
    EaLib("engine_core", "engine_core", [
        Object(Matching, "common/engine/core/engine_core_unity.cpp"),  # unity: 5 files
    ]),
    EaLib("engine_effects", "engine_effects", [
        Object(Matching, "common/engine/effects/engine_effects2_unity.cpp"),  # unity: 3 files
        Object(Matching, "common/engine/effects/engine_effects_unity.cpp"),  # unity: 8 files
    ]),
    EaLib("engine_graphics", "engine_graphics", [
        Object(Matching, "common/engine/graphics/engine_graphics_unity.cpp"),  # unity: 23 files
    ]),
    EaLib("engine_manager", "engine_manager", [
        # Auto-inlining: the static initializer inlines EResourceManager() (see
        # the pragma around EResourceMap::Remove in e_resourceman.cpp).
        Object(Matching, "common/engine/manager/engine_manager_unity.cpp"),  # unity: 26 files
    ]),
    EaLib("engine_ngc", "engine_ngc", [
        Object(Matching, "common/engine/ngc/engine_ngc_unity.cpp"),  # unity: 34 files
    ]),
    EaLib("engine_resource", "engine_resource", [
        Object(Matching, "common/engine/resource/engine_resource_unity.cpp"),  # unity: 26 files
    ]),
    EaLib("engine_utility", "engine_utility", [
        Object(Matching, "common/engine/utility/e_cheatmenu.cpp"),
        Object(Matching, "common/engine/utility/engine_utility_unity.cpp"),  # unity: 18 files
    ]),
    # ---------------------------------------------------- EA: base
    EaLib("base", "base", [
        Object(Matching, "common/base/core/base_core_engine_dependencies_unity.cpp"),  # unity: 4 files
        Object(Matching, "common/base/core/base_core_unity.cpp"),  # unity: 57 files
        Object(Matching, "common/base/ngc/base_ngc_unity.cpp"),  # unity: 7 files
    ]),
    # --------------------------------------------------- EA: EASTL
    EaLib("EASTL", "eastl", [
        Object(Matching, "common/Eastl/1.03.00/source/string.cpp"),
        Object(Matching, "common/Eastl/1.03.00/source/fixed_pool.cpp"),
        Object(Matching, "common/Eastl/1.03.00/source/hashtable.cpp"),
        Object(Matching, "common/Eastl/1.03.00/source/red_black_tree.cpp"),
    ]),
    # ----------------------------------------------------- EA: Apt
    AptLib([
        Object(Matching, "target/external/apt/source/Apt/Apt.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptActionInterpreter.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptAnimation.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptArray.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptCharacter.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptCharacterInstButton.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptCIH.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptDate.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptDisplayList.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptGC.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptInput.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptLoad.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptMath.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptMiscObjects.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptMovie.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptNativeHash.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptRand.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptRenderingContext.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptSound.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptSpriteMembers.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptStageMembers.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptString.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptTextFormat.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValue.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValueFactory.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValueGCAllocator.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptGlobalExtensionObject.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptXmlMembers.cpp"),
        Object(Matching, "target/external/apt/source/Apt/DogmaAllocator.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptGlobalObject.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptObject.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptScriptColour.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptScriptFunction.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptXml.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptXmlAttributes.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptObject/AptXmlNode.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValue/AptBoolean.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValue/AptFloat.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValue/AptInteger.cpp"),
        Object(Matching, "target/external/apt/source/Apt/AptValue/AptValueVector.cpp"),
        Object(Matching, "target/external/apt/source/Apt/string/EAString.cpp"),
        Object(Matching, "target/external/apt/source/Apt/string/StringPool.cpp"),
    ]),
]
# @@END GENERATED LIBS

# Donor sources that are still unfinished and don't compile yet. objdiff needs
# a compiled base object for every unit whose source exists, so these are
# hidden from it (reported like any not-yet-started unit) until they build.
# Remove an entry once its file compiles.
WIP_SOURCES = {
}
for _lib in config.libs:
    for _obj in _lib["objects"]:
        if _obj.name in WIP_SOURCES:
            _obj.options["source"] = _obj.name + ".wip-disabled"

# `Matching` above is about the Wii. The PS2 executable is linked from its split assembly, except for the units in
# PS2_LINKED; the others are compiled as well, for objdiff to compare. To link a unit from source, give it its own
# .data, .bss, ... in the config.yml of both PS2 versions, then add it to PS2_LINKED.
PS2_LINKED = {
    "common/base/core/base_core_engine_dependencies_unity.cpp",
    "common/base/core/base_core_unity.cpp",
    "common/base/ps2/base_ps2_unity.cpp",
    "common/Eastl/1.03.00/source/fixed_pool.cpp",
    "common/Eastl/1.03.00/source/hashtable.cpp",
    "common/Eastl/1.03.00/source/red_black_tree.cpp",
    "common/Eastl/1.03.00/source/string.cpp",
    "common/engine/core/engine_core_unity.cpp",
    "common/engine/effects/engine_effects2_unity.cpp",
    "common/engine/effects/engine_effects_unity.cpp",
    "common/engine/graphics/engine_graphics_unity.cpp",
    "common/engine/manager/engine_manager_unity.cpp",
    "common/engine/ps2/engine_ps2_unity.cpp",
    "common/engine/resource/engine_resource_unity.cpp",
    "common/engine/utility/engine_utility_unity.cpp",
    "common/engine/utility/e_cheatmenu.cpp",
    "target/external/apt/source/Apt/Apt.cpp",
    "target/external/apt/source/Apt/AptActionInterpreter.cpp",
    "target/external/apt/source/Apt/AptAnimation.cpp",
    "target/external/apt/source/Apt/AptArray.cpp",
    "target/external/apt/source/Apt/AptCIH.cpp",
    "target/external/apt/source/Apt/AptCharacter.cpp",
    "target/external/apt/source/Apt/AptCharacterInstButton.cpp",
    "target/external/apt/source/Apt/AptDate.cpp",
    "target/external/apt/source/Apt/AptDisplayList.cpp",
    "target/external/apt/source/Apt/ps2/AptFastStack.cpp",
    "target/external/apt/source/Apt/AptGC.cpp",
    "target/external/apt/source/Apt/AptInput.cpp",
    "target/external/apt/source/Apt/AptLoad.cpp",
    "target/external/apt/source/Apt/AptMath.cpp",
    "target/external/apt/source/Apt/AptMiscObjects.cpp",
    "target/external/apt/source/Apt/AptMovie.cpp",
    "target/external/apt/source/Apt/AptNativeHash.cpp",
    "target/external/apt/source/Apt/AptObject/AptGlobalExtensionObject.cpp",
    "target/external/apt/source/Apt/AptObject/AptGlobalObject.cpp",
    "target/external/apt/source/Apt/AptObject/AptObject.cpp",
    "target/external/apt/source/Apt/AptObject/AptScriptColour.cpp",
    "target/external/apt/source/Apt/AptObject/AptScriptFunction.cpp",
    "target/external/apt/source/Apt/AptObject/AptXml.cpp",
    "target/external/apt/source/Apt/AptObject/AptXmlAttributes.cpp",
    "target/external/apt/source/Apt/AptObject/AptXmlNode.cpp",
    "target/external/apt/source/Apt/AptRand.cpp",
    "target/external/apt/source/Apt/AptRenderingContext.cpp",
    "target/external/apt/source/Apt/AptSound.cpp",
    "target/external/apt/source/Apt/AptSpriteMembers.cpp",
    "target/external/apt/source/Apt/AptStageMembers.cpp",
    "target/external/apt/source/Apt/AptString.cpp",
    "target/external/apt/source/Apt/AptTextFormat.cpp",
    "target/external/apt/source/Apt/AptValue.cpp",
    "target/external/apt/source/Apt/AptValue/AptBoolean.cpp",
    "target/external/apt/source/Apt/AptValue/AptFloat.cpp",
    "target/external/apt/source/Apt/AptValue/AptInteger.cpp",
    "target/external/apt/source/Apt/AptValue/AptValueVector.cpp",
    "target/external/apt/source/Apt/AptValueFactory.cpp",
    "target/external/apt/source/Apt/AptValueGCAllocator.cpp",
    "target/external/apt/source/Apt/AptXmlMembers.cpp",
    "target/external/apt/source/Apt/DogmaAllocator.cpp",
    "target/external/apt/source/Apt/string/EAString.cpp",
    "target/external/apt/source/Apt/string/StringPool.cpp",
    "target/game/animation/game_animation_unity.cpp",
    "target/game/cas/game_cas_unity.cpp",
    "target/game/game_misc_unity.cpp",
    "target/game/game_unity.cpp",
    "target/game/interactor/game_interactor_unity.cpp",
    "target/game/level/game_level_unity.cpp",
    "target/game/simulator/core/bomb.cpp",
    "target/game/simulator/core/game_simulator_core_unity.cpp",
    "target/game/simulator/core/syncaudio.cpp",
    "target/game/simulator/core/game_simulator_core2_unity.cpp",
    "target/game/simulator/objectdata/game_simulator_objectdata_unity.cpp",
    "target/game/simulator/objectdata/objectdatafactory.cpp",
    "target/game/simulator/utility/game_simulator_utility_unity.cpp",
    "target/game/statemachine/game_statemachine_unity.cpp",
    "target/game/ui/core/game_ui_core_unity.cpp",
    "target/game/ui/targets/game_ui_targets_cas_unity.cpp",
    "target/game/ui/targets/game_ui_targets_s2c_unity.cpp",
    "target/game/ui/targets/game_ui_targets_tsc5_unity.cpp",
    "target/game/ui/targets/game_ui_targets_tsc6_unity.cpp",
    "target/game/weather/weather_unity.cpp",
}

# When each unit of the original was compiled, for the units that contain the time.
PS2_BUILD_TIMES = {
    "SLUS-21664": {
        "common/base/ps2/base_ps2_unity.cpp": "16:04:12",
        "common/engine/core/engine_core_unity.cpp": "16:04:23",
        "common/engine/graphics/engine_graphics_unity.cpp": "16:04:26",
        "common/engine/manager/engine_manager_unity.cpp": "16:04:27",
        "common/engine/ps2/engine_ps2_unity.cpp": "16:04:27",
        "common/engine/resource/engine_resource_unity.cpp": "16:04:28",
        "target/game/animation/game_animation_unity.cpp": "16:04:46",
        "target/game/cas/game_cas_unity.cpp": "16:04:48",
        "target/game/game_unity.cpp": "16:06:01",
        "target/game/interactor/game_interactor_unity.cpp": "16:04:48",
        "target/game/level/game_level_unity.cpp": "16:04:51",
        "target/game/simulator/core/game_simulator_core2_unity.cpp": "16:05:07",
        "target/game/simulator/core/game_simulator_core_unity.cpp": "16:05:07",
        "target/game/simulator/core/syncaudio.cpp": "16:04:47",
        "target/game/statemachine/game_statemachine_unity.cpp": "16:05:22",
        "target/game/ui/core/game_ui_core_unity.cpp": "16:05:22",
        "target/game/ui/targets/game_ui_targets_cas_unity.cpp": "16:05:33",
        "target/game/ui/targets/game_ui_targets_s2c_unity.cpp": "16:05:37",
        "target/game/ui/targets/game_ui_targets_tsc5_unity.cpp": "16:05:46",
        "target/game/ui/targets/game_ui_targets_tsc6_unity.cpp": "16:05:47",
        "target/game/weather/weather_unity.cpp": "16:06:04",
    },
    "SLES-54903": {
        "common/base/ps2/base_ps2_unity.cpp": "18:12:29",
        "common/engine/core/engine_core_unity.cpp": "18:12:40",
        "common/engine/graphics/engine_graphics_unity.cpp": "18:12:43",
        "common/engine/manager/engine_manager_unity.cpp": "18:12:44",
        "common/engine/ps2/engine_ps2_unity.cpp": "18:12:44",
        "common/engine/resource/engine_resource_unity.cpp": "18:12:45",
        "target/game/animation/game_animation_unity.cpp": "18:13:03",
        "target/game/cas/game_cas_unity.cpp": "18:13:04",
        "target/game/game_unity.cpp": "18:14:18",
        "target/game/interactor/game_interactor_unity.cpp": "18:13:05",
        "target/game/level/game_level_unity.cpp": "18:13:08",
        "target/game/simulator/core/game_simulator_core2_unity.cpp": "18:13:25",
        "target/game/simulator/core/game_simulator_core_unity.cpp": "18:13:25",
        "target/game/simulator/core/syncaudio.cpp": "18:13:04",
        "target/game/statemachine/game_statemachine_unity.cpp": "18:13:38",
        "target/game/ui/core/game_ui_core_unity.cpp": "18:13:38",
        "target/game/ui/targets/game_ui_targets_cas_unity.cpp": "18:13:50",
        "target/game/ui/targets/game_ui_targets_s2c_unity.cpp": "18:13:53",
        "target/game/ui/targets/game_ui_targets_tsc5_unity.cpp": "18:14:03",
        "target/game/ui/targets/game_ui_targets_tsc6_unity.cpp": "18:14:04",
        "target/game/weather/weather_unity.cpp": "18:14:21",
    },
}

if PS2:
    # EA's code that only the PS2 has. What it replaces (ngc/, wii/) is not in the PS2 split.
    config.libs.append(EaLib("ps2", "base", [
        Object(Matching, "common/base/ps2/base_ps2_unity.cpp"),
    ]))
    config.libs.append(EaLib("ps2", "engine", [
        Object(Matching, "common/engine/ps2/engine_ps2_unity.cpp"),
    ]))
    config.libs.append(AptLib([
        Object(Matching, "target/external/apt/source/Apt/ps2/AptFastStack.cpp"),
    ]))
    _build_times = PS2_BUILD_TIMES[config.version]
    for _lib in config.libs:
        for _obj in _lib["objects"]:
            _obj.completed = _obj.name in PS2_LINKED
            if _obj.name in _build_times:
                _build_time = f"-DE_BUILD_TIME={_build_times[_obj.name]}"
                _obj.options["extra_cflags"] = [*_obj.options["extra_cflags"], _build_time]

# Objects that aren't linked into the matching build are still compiled so
# objdiff can diff them. Define NON_MATCHING for those (and for everything in
# --non-matching builds), following the donor projects' convention of
# `#ifndef NON_MATCHING / #error ... not yet matched / #endif` guards.
for _lib in config.libs:
    for _obj in _lib["objects"]:
        if not _obj.completed or config.non_matching:
            _obj.options["extra_cflags"] = [*_obj.options["extra_cflags"], "-DNON_MATCHING"]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    # EA's own code: the game, the engine and the libraries EA wrote.
    ProgressCategory("ea", "EA code"),
    ProgressCategory("game", "Game"),
    ProgressCategory("game_simulator", "Game: simulator"),
    ProgressCategory("game_animation", "Game: animation"),
    ProgressCategory("game_cas", "Game: Create-a-Sim"),
    ProgressCategory("game_interactor", "Game: interactor"),
    ProgressCategory("game_level", "Game: level"),
    ProgressCategory("game_statemachine", "Game: state machine"),
    ProgressCategory("game_ui", "Game: UI"),
    ProgressCategory("game_app", "Game: app, Wii, weather & misc"),
    ProgressCategory("engine", "Engine"),
    ProgressCategory("engine_core", "Engine: core"),
    ProgressCategory("engine_effects", "Engine: effects"),
    ProgressCategory("engine_graphics", "Engine: graphics"),
    ProgressCategory("engine_manager", "Engine: manager"),
    ProgressCategory("engine_ngc", "Engine: NGC/Wii platform layer"),
    ProgressCategory("engine_resource", "Engine: resource"),
    ProgressCategory("engine_utility", "Engine: utility"),
    ProgressCategory("base", "Base"),
    ProgressCategory("eastl", "EASTL"),
    ProgressCategory("apt", "Apt (Flash UI)"),
]
# What we don't decompile, so it doesn't count towards the progress. The names are spelled out so that
# anything of EA's that has no source yet still counts.
if PS2:
    config.progress_exclude = [
        "startup",
        "libgcc",
        "libscf",
        "libcdvd",
        "libm",
        "multistream",
        "sony_libs",
        "data/libs/",
        # The vector unit's microcode
        "data/vutext",
        # Header strings and variables of files without code, whose names are unknown
        "data/unknown/",
        # The ELF file's own headers and tables
        "data/elf_header",
        "data/rest",
    ]
else:
    config.progress_exclude = [
        "revolution/",
        "homebuttonLib/",
        "MetroTRK/",
        "MSL_C/",
        "Runtime.PPCEABI.H/",
        # Padding between library files, in R42E69 and R42P69
        "auto_03_80413E6C_text",
        "auto_07_8045CA88_data",
        "auto_07_80475E30_data",
        "auto_03_80415A74_text",
        "auto_07_80460728_data",
        "auto_07_80479AD0_data",
    ]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # Castaway: on. With "none" a function that loads a different float literal, or a
    # different string, than retail still scored 100% (74 such functions on 2026-11-15).
    "--config",
    "functionRelocDiffs=data_value",
]
if PS2:
    config.objdiff_options = {"mips.instrCategory": "r5900"}
    config.progress_report_args = [
        # Most data of the PS2 executable has no name yet, so a relocation cannot be compared by its target.
        "--config",
        "functionRelocDiffs=none",
        "--config",
        "mips.instrCategory=r5900",
    ]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
