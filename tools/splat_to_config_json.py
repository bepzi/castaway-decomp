#!/usr/bin/env python3

###
# Splits the ELF according to the config.yml and generates a config.json based on it
#
# Usage:
#   python3 tools/splat_to_config_json.py config/VERSION/config.yml build/VERSION
###

import argparse
from pathlib import Path
import json
import re
import shutil
import splat
import splat.scripts.split as split
from splat.util import options

# Where a segment that is never loaded (the section headers after the image) sits while linking.
UNMAPPED_VRAM = 0x70000000

# The largest alignment to assume for a section of a split object.
MAX_ALIGN = 128

# Uninitialised variables that any number of units may declare ("common"). The linker lays these out by itself, small ones
# apart, in the order it first reads their names.
COMMON_SECTIONS = (".scommon", "COMMON")
VARIABLE = re.compile(r"^dlabel (?P<name>\S+)\n\s*/\* (?P<address>[0-9A-F]+) \*/\s*\.space (?P<size>\w+)", re.MULTILINE)
SYMBOL = re.compile(r"[\w$.]+")

# A function that still has its address for a name, as splat writes it.
FUNCTION_BLOCK = re.compile(
    r"^glabel (?P<name>func_[0-9A-F]{8})\n(?P<code>.*?)^endlabel (?P=name)\n", re.MULTILINE | re.DOTALL
)
INSTRUCTION = re.compile(r"/\* \w+ [0-9A-F]{8} ([0-9A-F]{8}) \*/\s+(\S+)")
BRANCH = re.compile(r"\*/\s+b")
JUMP = re.compile(r"(j|jr|b\w*)$")


def write_ldscript(path: Path, entries: list) -> None:
    """Write a linker script that lays the image out in file order.

    splat's own script groups sections by type and names objects by splat's paths. The PS2 executable has .text.animation
    after .vutext, and an object comes from either src/ or the split, so objects are matched by unit name instead.
    """
    segments = {}
    for entry in entries:
        segments.setdefault(id(entry.segment.parent or entry.segment), []).append(entry)

    lines = ["SECTIONS", "{"]
    for group in segments.values():
        top = group[0].segment.parent or group[0].segment
        loaded = [e for e in group if not e.noload]
        bss = [e for e in group if e.noload]
        vram = top.vram_start
        if vram is None:
            vram = 0 if top.rom_start == 0 else UNMAPPED_VRAM
        lines.append(f"    .{top.name} {vram:#x} : AT({top.rom_start:#x})")
        lines.append("    {")
        lines.append("        FILL(0x00000000);")
        for entry in sorted(loaded, key=lambda e: e.segment.rom_start):
            lines += section_lines(entry)
        lines.append("    }")
        if bss:
            lines.append(f"    _gp = {options.opts.ld_gp_expression};")
            lines.append("    .bss (NOLOAD) :")
            lines.append("    {")
            for entry in sorted(bss, key=lambda e: e.segment.vram_start):
                lines += section_lines(entry)
            lines.append("    }")
    lines.append("}")
    # splat lists some names here that it does define, at addresses inside of a word
    undefined_syms = options.opts.undefined_syms_auto_path.read_text(encoding="UTF-8")
    lines += [f"PROVIDE({line.removesuffix(';')});" for line in undefined_syms.splitlines() if line]
    path.write_text("\n".join(lines) + "\n", encoding="UTF-8")


def section_lines(entry) -> list[str]:
    lines = [f"        . = ALIGN({entry.segment.align});"] if entry.segment.align else []
    if is_common(entry):
        return [*lines, f"        *({entry.segment.linker_section});"]
    return [*lines, f"        *{object_name(entry)}({entry.section_link});"]


def section_alignment(entry) -> int:
    """Return the alignment that the address of a split section shows."""
    align = MAX_ALIGN
    while (entry.segment.vram_start or 0) % align:
        align //= 2
    return align


def is_unit_data(entry) -> bool:
    """Whether this is a unit's .data, .bss, ... section: splat writes it into the unit's own assembly file."""
    return entry.segment.type.startswith(".")


def is_common(entry) -> bool:
    return entry.segment.linker_section in COMMON_SECTIONS


def is_second_code_section(entry) -> bool:
    """Whether this is code that a unit has outside .text. It is named after the unit and the section."""
    return entry.segment.linker_section is not None


def is_data_only_unit(entry) -> bool:
    """Whether this is data of a unit without code. splat writes each section of such a unit into a file of its own."""
    return entry.segment.type in ("data", "rodata", "bss") and entry.segment.name.endswith((".cpp", ".c"))


def unit_name(entry) -> str:
    if is_data_only_unit(entry):
        return entry.segment.name
    if is_unit_data(entry) or is_second_code_section(entry):
        return entry.segment.name.removesuffix(entry.section_link)
    return entry.src_paths[0].relative_to(options.opts.asm_path).as_posix().removesuffix(".s")


def object_name(entry) -> str:
    return "/" + unit_name(entry).removesuffix(".cpp").removesuffix(".c") + ".o"


def append_section(unit_path: Path, section_path: Path) -> None:
    """Add a section that splat wrote into a file of its own to its unit's assembly file."""
    text = section_path.read_text(encoding="UTF-8")
    with unit_path.open("a", encoding="UTF-8") as f:
        f.write("\n" + text[text.index(".section") :])


def read_common_variables(asm_path: Path) -> dict[str, str]:
    """Return the directive that declares each variable of a common section that splat wrote as a .bss section."""
    variables = {}
    for m in VARIABLE.finditer(asm_path.read_text(encoding="UTF-8")):
        address, size = int(m["address"], 16), int(m["size"], 0)
        align = 8
        while size <= align // 2 or address % align:
            align //= 2
        variables[m["name"]] = f".comm {m['name']}, {size:#x}, {align}"
    return variables


def declare_common_variables(asm_paths: list[Path], variables: dict[str, str]) -> None:
    """Declare the common variables in the units that use them. splat only refers to them.

    A unit may have declared a variable without using it. The linker read every variable before the ones that follow it
    in memory, so a unit that is the first to use one also declares those in front of it that no unit has used yet.
    """
    texts = [path.read_text(encoding="UTF-8") for path in asm_paths]
    used = [variables.keys() & set(SYMBOL.findall(text)) for text in texts]
    first = len(texts)
    for name in reversed(variables):
        first = next((i for i, names in enumerate(used[:first]) if name in names), first)
        if first < len(texts):
            used[first].add(name)
    for path, text, names in zip(asm_paths, texts, used):
        lines = [directive for name, directive in variables.items() if name in names]
        if lines:
            path.write_text("\n".join(lines) + "\n\n" + text, encoding="UTF-8")


def drop_leftover_labels(asm_path: Path) -> None:
    """Take the labels off what the original linker left of the unused functions it stripped.

    It cleared a function in steps of eight bytes, so one with an odd number of instructions kept its last instruction,
    followed by a nop. splat takes a run of these for a function, which no source could match.
    """
    text = asm_path.read_text(encoding="UTF-8")
    asm_path.write_text(FUNCTION_BLOCK.sub(lambda m: m[0] if is_function(m) else m["code"], text), encoding="UTF-8")


def add_loop_labels(asm_path: Path) -> None:
    """Give a function that branches to its own start a local label there.

    GNU as leaves a branch to a global label to the linker, but ps2ld can't resolve it.
    """
    lines = asm_path.read_text(encoding="UTF-8").splitlines()
    start, name = 0, None
    for i, line in enumerate(lines):
        if line.startswith("glabel "):
            start, name = i, line.split()[1].rstrip(",")
        elif name and line.endswith(f" {name}") and BRANCH.search(line):
            lines[start] = lines[start].removesuffix("\n1:") + "\n1:"
            lines[i] = line.removesuffix(name) + "1b"
    asm_path.write_text("\n".join(lines) + "\n", encoding="UTF-8")


def is_function(block: re.Match) -> bool:
    words = INSTRUCTION.findall(block["code"])
    return any(word != "00000000" for word, _ in words[1::2]) or any(JUMP.match(name) for _, name in words)


def generate_config_json(config_yml: Path, build_folder: Path) -> tuple[str, list[Path]]:
    split.main(
        [config_yml],
        modes="all",
        verbose=False,
        use_cache=False,  # the cache does not notice changes to symbols.txt
    )

    # splat adds empty .data, .bss, ... entries to every unit; only those in the config have an address
    linker_entries = [
        e for e in split.linker_writer.entries if e.object_path is not None and not e.segment.is_auto_segment
    ]
    write_ldscript(build_folder / "ldscript.ld", linker_entries)

    config_json = {
        "version": "1.7.0",
        "name": "main",
        "module_id": 0,  # TODO for rels
        "ldscript": (build_folder / "ldscript.ld").as_posix(),
        "entry": "__start",  # TODO
        "units": [],
        "extract": [],
        "modules": [],
        "links": [],
    }

    asm_paths = {}
    code_paths = []
    alignments = {}
    for entry in linker_entries:
        if is_common(entry):
            continue
        name = unit_name(entry)
        alignments.setdefault(name, {})[entry.section_link] = section_alignment(entry)
        if is_unit_data(entry):
            continue
        if name in asm_paths:
            append_section(asm_paths[name], entry.src_paths[0])
            continue
        asm_paths[name] = entry.src_paths[0]
        if is_data_only_unit(entry):
            asm_paths[name] = options.opts.asm_path / f"{name}.s"
            asm_paths[name].parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(entry.src_paths[0], asm_paths[name])
        if entry.segment.type == "asmtu":
            drop_leftover_labels(entry.src_paths[0])
            add_loop_labels(entry.src_paths[0])
            code_paths.append(entry.src_paths[0])
        obj_path = (build_folder / "obj").as_posix() + object_name(entry)
        config_json["units"].append(
            {
                "object": obj_path,
                "name": name,
                "autogenerated": False,  # TODO
                "code_size": 0,  # these are not needed
                "data_size": 0,
                "section_alignments": alignments[name],
            }
        )

    for entry in linker_entries:
        if is_common(entry):
            declare_common_variables(code_paths, read_common_variables(entry.src_paths[0]))

    dependencies = [
        options.opts.target_path,
        *(path for path in options.opts.symbol_addrs_paths if path.is_file()),
        *(path for path in options.opts.reloc_addrs_paths if path.is_file()),
    ]
    return json.dumps(config_json), dependencies


def main() -> None:
    parser = argparse.ArgumentParser(
        description="""Splits the configured binary and generates a config.json"""
    )
    parser.add_argument(
        "yml_file",
        help="""Config yml in""",
    )
    parser.add_argument(
        "build_folder",
        help="""Build folder out""",
    )
    args = parser.parse_args()

    build_folder = Path(args.build_folder)
    config_path = build_folder / "config.json"
    output, dependencies = generate_config_json(Path(args.yml_file), build_folder)

    with config_path.open("w", encoding="UTF-8") as f:
        f.write(output)

    def dep_path(path: Path) -> str:
        return path.as_posix().replace(" ", "\\ ")

    with (build_folder / "dep").open("w", encoding="UTF-8") as f:
        f.write(f"{dep_path(config_path)}: {' '.join(map(dep_path, dependencies))}\n")


if __name__ == "__main__":
    main()
