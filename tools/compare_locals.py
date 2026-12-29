#!/usr/bin/env python3
"""Compare the variables of each function with those in the demo's debug records.

    python3 tools/compare_locals.py [--blocks] [UNIT ...]

MAIN.SYM lists the parameters and local variables of every function, including
those of inline functions that were expanded in it. This compiles each unit with
debug records of its own and prints the functions where the two lists differ:
"extra" is only in our source (an invented variable or inline helper), "missing"
only in the demo. A variable that is optimized away appears in neither. A label
that is jumped to is recorded too, and shown with a colon after its name. The
compiler records no const variable, so the ones that are set when the function runs
are compiled without const here: a needless one would otherwise stay unseen.

--blocks also compares the blocks that hold the variables: how they are nested,
what order they come in, and the order of the variables in them. A difference
shows early returns, inline functions and declarations that stand in another
place, even where the variables agree. It names the demo's line, counted from
the start of the function.
"""
import argparse
import difflib
import os
import re
import struct
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import canonical_compiler
from project_paths import DEFAULT_SYM, require_original

ROOT = Path(__file__).resolve().parent.parent
SDK_HEADERS = ROOT / "toolchain" / "psyq-4.6-sdk" / ".casefold-include"
FLAGS = ("-quiet", "-g", "-O2", "-fno-exceptions", "-fno-rtti", "-fvtable-thunks", "-G16", "-msoft-float", "-mno-abicalls")
VARIABLE_CLASSES = (1, 4, 9, 17)  # automatic, register, stack argument, register argument
LABEL_CLASS = 6
# A const local with a value that is not known when compiling, such as "const Sint32 count = Count();".
RUN_TIME_CONST = re.compile(rb"^([ \t]+(?:const )?[\w ]+ ?\*+ ?)const (?=\w+ ?=)|^([ \t]+)const (?=[\w ]+ \w+ ?= ?[^;]*[a-z]\w*(?:\(|\[|->|\.| \*))", re.M)
START, END = "{", "}"  # stand for the two ends of a block in the lists of records


def _name(data: bytes, at: int) -> tuple[str, int]:
    end = at + 1 + data[at]
    return data[at + 1:end].decode("latin1"), end


def demo_records(path: Path) -> dict[str, list[list[tuple[str, int]]]]:
    """Read the blocks and variables of each function, with the line of each block's ends.

    A function that several units emit, such as a destructor of a header, is in
    the file once for each of them.
    """
    data, at = path.read_bytes(), 8
    functions: dict[str, list[list[tuple[str, int]]]] = {}
    current = None
    sizes = {0x00: 0, 0x80: 0, 0x8A: 0, 0x08: 1, 0x82: 1, 0x84: 2, 0x86: 4}
    while at + 5 <= len(data):
        kind = data[at + 4]
        at += 5
        if kind in sizes:
            at += sizes[kind]
        elif kind in (1, 2, 5, 6):
            _, at = _name(data, at)
        elif kind == 0x88:
            _, at = _name(data, at + 4)
        elif kind == 0x8C:
            _, at = _name(data, at + 20)
            name, at = _name(data, at)
            current = []
            functions.setdefault(name, []).append(current)
        elif kind == 0x8E:
            at += 4
            current = None
        elif kind in (0x90, 0x92):
            if current is not None:
                current.append((START if kind == 0x90 else END, struct.unpack_from("<I", data, at)[0]))
            at += 4
        elif kind in (0x94, 0x96):
            storage = struct.unpack_from("<H", data, at)[0]
            if kind == 0x94:
                at += 8
            else:
                _, at = _name(data, at + 10 + 4 * struct.unpack_from("<H", data, at + 8)[0])
            name, at = _name(data, at)
            if current is not None and storage in VARIABLE_CLASSES:
                current.append((name, 0))
            elif current is not None and storage == LABEL_CLASS:
                current.append((f"{name}:", 0))
        else:
            raise SystemExit(f"{path}: unknown record {kind:#x} at {at - 1:#x}")
    return functions


def our_records(assembly: str) -> dict[str, list[str]]:
    """Read the blocks and variables of each function from the compiler's debug directives."""
    functions: dict[str, list[str]] = {}
    current = None
    for line in assembly.splitlines():
        if entry := re.match(r"\s*\.ent\s+(\S+)", line):
            current = functions.setdefault(entry[1], [])
        elif current is None:
            continue
        elif block := re.match(r"\s*\.(begin|bend)\s", line):
            current.append(START if block[1] == "begin" else END)
        elif record := re.search(r"\.def\s+([^;\s]+);.*?\.scl\s+(\d+);", line):
            if not record[1].startswith(".") and int(record[2]) in VARIABLE_CLASSES:
                current.append(record[1])
            elif int(record[2]) == LABEL_CLASS:
                current.append(f"{record[1]}:")
    return functions


def variables(records: list[str]) -> Counter:
    """Count the variables of a function, wherever they stand in it."""
    return Counter(name for name in records if name not in (START, END))


def block_differences(demo: list[tuple[str, int]], ours: list[str]) -> list[str]:
    """Describe where the blocks of one function differ, each with the demo's line."""
    # Our compiler records a label where it stands, the demo's where it is first jumped to.
    demo = [record for record in demo if not record[0].endswith(":")]
    ours = [name for name in ours if not name.endswith(":")]
    names = [name for name, _ in demo]
    found = []
    for kind, i, j, k, m in difflib.SequenceMatcher(None, names, ours, autojunk=False).get_opcodes():
        if kind != "equal":
            # The next end of a block in the demo, or the last one before.
            nearby = demo[i:] + demo[:i][::-1]
            line = next((number for name, number in nearby if name in (START, END)), 0)
            found.append(f"line {line}: demo [{' '.join(names[i:j])}], ours [{' '.join(ours[k:m])}]")
    return found


def compile_unit(unit: str, compiler: Path, folder: Path) -> dict[str, list[str]]:
    """Compile one unit with debug records and read its functions."""
    source = ROOT / "src" / f"{unit}.cpp"
    preprocess = [*canonical_compiler.preprocessor(source), f"-I{ROOT / 'src'}", f"-I{SDK_HEADERS}", str(source)]
    text = subprocess.run(preprocess, capture_output=True, check=True).stdout
    plain, out = folder / f"{unit}.i", folder / f"{unit}.s"
    plain.write_bytes(RUN_TIME_CONST.sub(rb"\1\2", text))
    subprocess.run([str(compiler), *FLAGS, str(plain), "-o", str(out)], capture_output=True, check=True)
    return our_records(out.read_text("latin1"))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("units", nargs="*", help="units such as PHYSICS; all when none is named")
    parser.add_argument("--blocks", action="store_true", help="also compare the nesting and order of the blocks")
    options = parser.parse_args()
    units = options.units or sorted(path.stem for path in (ROOT / "src").glob("*.cpp"))
    if unknown := [unit for unit in units if not (ROOT / "src" / f"{unit}.cpp").is_file()]:
        parser.error(f"no C++ unit is named {', '.join(unknown)}")
    demo = demo_records(require_original(DEFAULT_SYM))
    compiler = canonical_compiler.verified_cxx_compiler()
    compared = different = other_blocks = 0
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(os.cpu_count()) as pool:
        for unit, functions in zip(units, pool.map(lambda unit: compile_unit(unit, compiler, Path(folder)), units)):
            for function, ours in functions.items():
                if function not in demo:
                    continue
                compared += 1
                # Of a function that the demo has more than once, the copy that agrees best counts.
                expected = max(demo[function], key=lambda copy: [name for name, _ in copy] == ours)
                theirs = variables([name for name, _ in expected])
                extra, missing = variables(ours) - theirs, theirs - variables(ours)
                if extra or missing:
                    different += 1
                    print(f"{unit} {function}: extra {dict(extra)}, missing {dict(missing)}")
                if options.blocks and (found := block_differences(expected, ours)):
                    other_blocks += 1
                    print(f"{unit} {function}: " + "; ".join(found))
    print(f"{compared - different} of {compared} functions have the demo's variables")
    if options.blocks:
        print(f"{compared - other_blocks} of {compared} functions have the demo's blocks")
    return 0


if __name__ == "__main__":
    sys.exit(main())
