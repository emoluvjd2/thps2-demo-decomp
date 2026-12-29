#!/usr/bin/env python3
"""Count what in src/ still reads as decompiler output rather than as written source.

    python3 tools/hygiene_audit.py                      # totals and the files with most
    python3 tools/hygiene_audit.py --sites goto         # every site of one category
    python3 tools/hygiene_audit.py --sites goto BADDY   # ... in one file, by stem

The counts are mechanical: a pattern over the code with comments and literals
blanked, or over the comments alone.  They say where to look, not what is
wrong: a `goto try_again` retry loop and a cast of an allocator's result are
ordinary source and stay counted.  Inline assembly is not counted in
`gte_extensions.h`, the one header that has it.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
SRC = REPO / "src"

TOKEN = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
INTEGER = r"(?:unsigned(?:\s+(?:int|short|char|long))?|Uint32|Uint16|Uint8|u_int|u_short|u_char|u_long)"
SCALAR = (r"(?:(?:unsigned|signed)(?:\s+(?:int|short|char|long))?|int|short|char|long|bool"
          r"|[US]int(?:8|16|32)|u_int|u_short|u_char|u_long)")
# Names a disassembler or a matching session makes up.  `foo1`, `_x`, `temp1`, `tmp1` and
# `zero` are not here: MAIN.SYM records them as the programmers' own.
TOOL_NAME = (r"[a-z]{1,2}Var\d+|local_[0-9a-f]+|param_\d+|(?:DAT|FUN|PTR|LAB|UNK|SUB)_[0-9A-Fa-f]+"
             r"|unk_?[0-9A-Fa-f]+|field_?0?x?[0-9A-Fa-f]{2,}|[avts]\d[vV]al|\w*[a-z]Reg\d*|sub_[0-9A-Fa-f]+")
NUMBER_WORD = r"zero|one|two|three|four|eight|sixteen|negOne|minusOne|negativeOne"

# Patterns over the code view: category -> (what it is, pattern).
CODE = {
    "register": ("the register keyword", r"\bregister\b"),
    "asm": ("inline assembly", r"\b(?:asm|__asm__)\b"),
    "attribute": ("compiler attributes", r"__attribute__"),
    "pragma": ("pragmas", r"^[ \t]*#[ \t]*pragma\b"),
    "extern_in_cpp": ("extern declarations in a .cpp file", r"\bextern\b(?!\s*\")"),
    "extern_c": ('extern "C" declarations', r"\bextern\s*\""),
    "statement_macro": ("macros wrapped in do { } while (0)", r"\bdo\b[ \t\\\n]*\{(?:[^{}]|\{[^{}]*\})*\}[ \t\\\n]*while\s*\(\s*0\s*\)"),
    "mangled_name": ("mangled names", r"\b[A-Za-z]\w*?__(?:\d+[A-Za-z]\w*|F[A-Za-z0-9_]+)\b"),
    "goto": ("goto statements", r"\bgoto\b"),
    "keyword_cast": ("reinterpret_cast, static_cast, const_cast", r"\b(?:reinterpret|static|const)_cast\s*<"),
    "pointer_cast": ("C-style casts to a pointer type",
                     r"(?<![\w\]\)])[ \t]*\(\s*(?:const\s+)?(?:struct\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*"
                     r"(?:\s*::\s*\w+)?\s*(?:const\s*)?\*+\s*(?:const\s*)?\)\s*(?=[A-Za-z_&(*~!0-9-])"),
    "scalar_cast": ("C-style casts to an arithmetic type",
                    rf"(?<![\w\]\)])\(\s*(?:const\s+)?{SCALAR}\s*\)\s*(?=[A-Za-z_&(*~!0-9-])"),
    "functional_cast": ("arithmetic types called like functions, as in Sint32(Uint32(x) * y)",
                        rf"(?<![\w.>:])(?<!new )(?<!operator ){SCALAR}\s*\((?!\s*[)*])"),
    "byte_offset": ("arithmetic on a byte pointer or a typed read at a numeric offset",
                    r"\(\s*(?:unsigned\s+|signed\s+)?(?:char|Uint8|Sint8|u_char)\s*\*\s*\)\s*\(?\s*[A-Za-z_&][\w.\[\]>-]*"
                    r"\s*\)?\s*[+-](?![+\-=>])"
                    r"|\*\s*\(\s*[\w\s]+?\*\s*\)\s*\([^()\n]*?[+-]\s*(?:0x[0-9A-Fa-f]+|\d+)\s*\)"),
    "literal_address": ("memory addresses written as numbers", r"\b0x(?:80[01](?!00000)[0-9A-Fa-f]{5}|1[Ff][08]0[0-9A-Fa-f]{4})\b"),
    "placeholder_name": ("names a tool or a hurried edit left behind",
                         rf"\b(?:{TOOL_NAME})\b"
                         rf"|\b(?:int|short|char|long|unsigned|[US]int(?:8|16|32))\s+(?:{NUMBER_WORD})\s*=(?!=)"),
    "assign_in_condition": ("an assignment inside a comma expression",
                            r"(?<!for)(?<!for )\(\s*(?!(?:unsigned\s+)?(?:int|char|short|long|bool|[US]int(?:8|16|32))\s)[A-Za-z_][\w.\[\]>*\s-]*=(?!=)[^;(){}]*,"),
    "range_idiom": ("range tests written as an unsigned sum or difference",
                    rf"\(\s*{INTEGER}\s*\)\s*\(\s*[\w.\[\]>*\s&(),-]+[+-]\s*(?:0x[0-9A-Fa-f]+|\d+|'.'|[A-Z]\w*)\s*\)\s*[<>](?![<>])"),
}
# Patterns over single comment lines.
COMMENT = {
    "address_note": ("addresses of the original binary in comments",
                     r"\b0x80[0-9A-Fa-f]{6}\b|\bAddress:|\bAddress range:|\bObject:[^\n]*\btext\b"),
    "compiler_talk": ("comments about registers, the compiler or matching",
                      r"(?i)\b(?:(?:return|result|argument|saved|temporary|same|free|spare|scratch) registers?"
                      r"|compilers?|codegen|regalloc|byte[- ]match\w*|delay slot|optimi[sz]er|cc1plus|gcc|egcs"
                      r"|(?:match(?:es|ing)?|differs? from) the (?:target|binary|original (?:code|binary))"
                      r"|instruction (?:order|count)|stack slot|basic block)\b"
                      r"|\$(?:v[01]|a[0-3]|t\d|s\d|gp|sp|ra)\b"),
}
OTHER = {
    "uncommented_function": "function definitions with no comment above them",
    "empty_comment": "comment blocks with nothing in them",
    "uncommented_routine": "exported assembly routines with no comment above them",
    "assembly_file": "assembly files that are part of the source",
}
# Categories that must stay at zero.
BANNED = ("register", "asm", "attribute", "pragma", "extern_in_cpp", "mangled_name")
# Sony-style GTE instruction macros are the one place inline assembly belongs,
# and with it comments on the registers an instruction sequence uses.
ASM_HEADERS = {"gte_extensions.h"}
HEADING = re.compile(r"^// (?:Types|Prototypes|Globals|Functions|Externs|Externals|Includes|Headers|Constants|Classes)\.?$")
EMPTY_COMMENT = re.compile(r"/\*[*\s]*\*/")


def split(text: str) -> tuple[str, list[tuple[int, str]]]:
    """The code with comments and literal contents blanked, and the comments as (offset, text)."""
    code, comments, last = [], [], 0
    for match in TOKEN.finditer(text):
        token = match.group(0)
        code.append(text[last:match.start()])
        if token[0] == "/":
            comments.append((match.start(), token))
            code.append(re.sub(r"[^\n]", " ", token))
        else:
            code.append(token[0] + " " * (len(token) - 2) + token[-1])
        last = match.end()
    code.append(text[last:])
    return "".join(code), comments


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def _without_groups(statement: str) -> str:
    """The statement with every parenthesised group removed."""
    out, depth = [], 0
    for char in statement:
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif depth == 0:
            out.append(char)
    return "".join(out)


def function_starts(code: str) -> list[int]:
    """Offsets where a function definition begins at file scope, in the code view."""
    starts, depth, start, i = [], 0, None, 0
    while i < len(code):
        char = code[i]
        if depth == 0 and start is None and char == "#":
            while i < len(code) and code[i] != "\n":
                i += 2 if code[i] == "\\" else 1
            continue
        if char == "{":
            if depth == 0 and start is not None:
                statement = code[start:i].strip()
                outside = _without_groups(statement)
                if re.search(r"\)\s*(?:const\s*)?$|\)\s*:[^;{}]*\)\s*$", statement) and "=" not in outside \
                        and not re.match(r"(?:struct|class|union|enum|namespace|typedef)\b", statement):
                    starts.append(start)
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                start = None
        elif depth == 0:
            if char == ";":
                start = None
            elif start is None and not char.isspace():
                start = i
        i += 1
    return starts


def method_starts(code: str) -> list[int]:
    """Offsets where a header defines a function, at file scope or inside a class."""
    starts, scopes, start, i = [], [], None, 0
    while i < len(code):
        char = code[i]
        if start is None and char == "#":
            while i < len(code) and code[i] != "\n":
                i += 2 if code[i] == "\\" else 1
            continue
        if char == "{":
            statement = code[start:i].strip() if start is not None else ""
            outside = _without_groups(statement)
            open_scope = all(scope == "class" for scope in scopes)
            if open_scope and re.search(r"\)\s*(?:const\s*)?$|\)\s*:[^;{}]*\)\s*$", statement) \
                    and "=" not in re.sub(r"\boperator\s*[^\w\s]+", "", outside):
                starts.append(start)
                scopes.append("body")
            elif open_scope and re.search(r"\b(?:struct|class|union|namespace|extern)\b", outside) and "=" not in outside:
                scopes.append("class")
            else:
                scopes.append("other")
            start = None
        elif char == "}":
            if scopes:
                scopes.pop()
            start = None
        elif char == ";":
            start = None
        elif char == ":" and start is not None and re.fullmatch(r"public|private|protected", code[start:i].strip()):
            start = None
        elif start is None and not char.isspace():
            start = i
        i += 1
    return starts


def assembly_sites(text: str) -> dict[str, list[tuple[int, str]]]:
    """The assembly file itself, and its exported routines without a comment above."""
    sites: dict[str, list[tuple[int, str]]] = {"assembly_file": [(1, "")]}
    lines = text.split("\n")
    exported = set(re.findall(r"^\s*\.(?:globl|global)\s+(\w+)", text, re.M))
    for number, line in enumerate(lines):
        label = re.match(r"(\w+):", line)
        if label and label.group(1) in exported:
            above = number - 1
            while above >= 0 and (not lines[above].strip() or re.match(r"\s*(?:\.|\w+:\s*$)", lines[above])):
                above -= 1
            if above < 0 or not re.search(r"\*/\s*$|^\s*(?://|#(?!\s*(?:define|include|if|else|endif|undef))|;)", lines[above]):
                sites.setdefault("uncommented_routine", []).append((number + 1, line.strip()))
    return sites


def has_comment_above(text: str, start: int) -> bool:
    """Whether the text just before `start` is a comment, section headings aside."""
    before = text[:start].rstrip()
    if before.endswith("*/"):
        return True
    last = before[before.rfind("\n") + 1:].strip()
    return last.startswith("//") and not HEADING.match(last)


def audit_text(name: str, text: str) -> dict[str, list[tuple[int, str]]]:
    """Every site in one file as category -> [(line, source line)]."""
    code, comments = split(text)
    lines = text.split("\n")
    sites: dict[str, list[tuple[int, str]]] = {}

    def add(category: str, offset: int) -> None:
        number = line_of(text, offset)
        sites.setdefault(category, []).append((number, lines[number - 1].strip()))

    for category, (_what, pattern) in CODE.items():
        if category == "extern_in_cpp" and not name.endswith(".cpp"):
            continue
        if category == "asm" and name in ASM_HEADERS:
            continue
        for match in re.finditer(pattern, code, re.M):
            add(category, match.start())
    for offset, comment in comments:
        position = offset
        for comment_line in comment.split("\n"):
            for category, (_what, pattern) in COMMENT.items():
                if category == "compiler_talk" and name in ASM_HEADERS:
                    continue
                if re.search(pattern, comment_line):
                    add(category, position)
            position += len(comment_line) + 1
        if EMPTY_COMMENT.fullmatch(comment):
            add("empty_comment", offset)
    if name.endswith((".cpp", ".h")):
        for start in function_starts(code) if name.endswith(".cpp") else method_starts(code):
            if not has_comment_above(text, start):
                add("uncommented_function", start)
    return sites


def audit(src: Path = SRC) -> dict[str, dict[str, list[tuple[int, str]]]]:
    """Every site under `src` as category -> file name -> [(line, source line)]."""
    found: dict[str, dict[str, list[tuple[int, str]]]] = {
        category: {} for category in (*CODE, *COMMENT, *OTHER)}
    for path in sorted(src.iterdir()):
        if path.suffix in (".cpp", ".h"):
            for category, sites in audit_text(path.name, path.read_text(errors="replace")).items():
                found[category][path.name] = sites
        elif path.suffix in (".s", ".S"):
            for category, sites in assembly_sites(path.read_text(errors="replace")).items():
                found[category][path.name] = sites
    return found


def totals(found: dict[str, dict[str, list]]) -> dict[str, int]:
    return {category: sum(len(sites) for sites in files.values()) for category, files in found.items()}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--sites", metavar="CATEGORY", help="list every site of this category")
    parser.add_argument("unit", nargs="?", help="with --sites: only files with this stem")
    args = parser.parse_args(argv)

    found = audit()
    if args.sites:
        if args.sites not in found:
            parser.error(f"unknown category {args.sites}; one of: {', '.join(found)}")
        for name, sites in found[args.sites].items():
            if args.unit and Path(name).stem.casefold() != args.unit.casefold():
                continue
            for number, line in sites:
                print(f"src/{name}:{number}: {line}")
        return 0

    described = {**{k: v[0] for k, v in CODE.items()}, **{k: v[0] for k, v in COMMENT.items()}, **OTHER}
    for category, files in found.items():
        total = sum(len(sites) for sites in files.values())
        worst = sorted(files.items(), key=lambda item: -len(item[1]))[:6]
        listed = ", ".join(f"{Path(name).name} {len(sites)}" for name, sites in worst)
        print(f"{category:<21}{total:>6}  in {len(files):>2} files  {described[category]}")
        if listed:
            print(f"{'':<29}{listed}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
