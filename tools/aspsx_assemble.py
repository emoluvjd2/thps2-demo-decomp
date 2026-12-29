#!/usr/bin/env python3
"""
aspsx_assemble.py — Assemble with ASPSX and read the comparison ELF symbols from its native object.

Usage:
    python3 aspsx_assemble.py input.s output.o [--gp SIZE] [--gte-marks]
        [--psyq-obj output.obj] [--runner COMMAND]

The native LNK v2 object supplies both the code and its section-relative
symbols. The link assigns the addresses.
"""

import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path

from canonical_compiler import ASSEMBLER as ASPSX_EXE
from canonical_compiler import DMPSX
from psyq_runner import (
    PsyqRunner,
    RunnerConfigurationError,
    run_bounded,
    select_psyq_runner,
)

SCRIPT_DIR = Path(__file__).parent
PROFILE_SH = SCRIPT_DIR / "tu_compiler_flags.sh"


def profile_gp_size() -> int:
    """The build's small-data threshold: THPS2_GP_SIZE in tools/tu_compiler_flags.sh."""
    result = subprocess.run(
        ["bash", "-c", f'source "{PROFILE_SH}"; printf "%s" "$THPS2_GP_SIZE"'],
        capture_output=True,
        text=True,
    )
    value = result.stdout.strip()
    if result.returncode != 0 or not value.isdigit():
        raise SystemExit(f"{PROFILE_SH} defines no THPS2_GP_SIZE")
    return int(value)


# ASPSX's -0 assembles a three-operand div/divu/rem/remu as the bare division
# plus mflo/mfhi, without the divide-by-zero and overflow checks.
ASPSX_OPTIONS = ("-0",)
PREPARE_SCRIPT = SCRIPT_DIR / "prepare_for_aspsx.py"

_LCOMM_ATTRIBUTION_RE = re.compile(
    rb"(?m)^([ \t]*)\.lcomm([ \t]+)"
    rb"([A-Za-z_.$][A-Za-z0-9_.$]*)"
    rb"([ \t]*,[ \t]*[0-9]+[ \t]*)(?=\r?$)"
)


def _timing_log(enabled: bool, label: str, start_time: float, extra: str = ""):
    if not enabled:
        return
    suffix = f" ({extra})" if extra else ""
    elapsed = time.perf_counter() - start_time
    print(f"[timing] {label}: {elapsed:.3f}s{suffix}", file=sys.stderr)


# ---------------------------------------------------------------------------
# LNK v2 records
# ---------------------------------------------------------------------------
#
# Layouts (little-endian; pstr is a u8 length followed by that many latin-1
# bytes; offsets in PATCH and line records count from the start of the most
# recent BYTES/ZEROES record):
#
#   op  record        payload
#    0  END           none; zero padding then SWITCH starts another command
#                     segment, anything else is the non-LNK trailer
#    2  BYTES         u16 size, size bytes
#    6  SWITCH        u16 section
#    8  ZEROES        u32 size
#   10  PATCH         u8 type, u16 offset, expression
#   12  XDEF          u16 id, u16 section, u32 offset, pstr name
#   14  XREF          u16 id, pstr name
#   16  SECTION       u16 id, u16 group, u8 alignment, pstr name
#   18  LOCAL         u16 section, u32 offset, pstr name (no id: no expression
#                     can name it)
#   28  FILENAME      u16 id, pstr name
#   46  PROCESSOR     u8 cpu
#   48  XBSS          u16 id, u16 section, u32 size, pstr name
#   50  SLD_INC       u16 offset                         line += 1
#   52  SLD_ADD8      u16 offset, u8 delta               line += delta
#   54  SLD_ADD16     u16 offset, u16 delta              line += delta
#   56  SLD_SET       u16 offset, u32 line               line = line
#   58  SLD_FILE      u16 offset, u32 line, u16 file id  line, file = line, file
#   60  SLD_END       u16 offset
#   74  FUNCTION      u16 section, u32 offset, u16 file id, u32 line,
#                     u16 frame register, u32 frame size, u16 return register,
#                     u32 mask, u32 mask offset, pstr name
#   76  FUNCTION_END  u16 section, u32 offset, u32 line
#   78  BLOCK         u16 section, u32 offset, u32 line
#   80  BLOCK_END     u16 section, u32 offset, u32 line
#   82  DEF           u16 section, u32 value, u16 class, u16 type, u32 size,
#                     pstr name
#   84  DEF2          u16 section, u32 value, u16 class, u16 type, u32 size,
#                     u16 dimension count, count x u32, pstr tag, pstr name
#
# Expressions: leaves 0 VALUE u32, 2 REF u16 symbol id, 4 SECTION_BASE u16,
# 12 SECTION_START u16, 22 SECTION_END u16; binary operators 44 ADD, 46 SUB,
# 50 DIV, 54 EXEC, each followed by its two operands.
#
# Evidence for the debug-record layouts (2026-09-15): 90 units compiled with -g and
# assembled by ASPSX 2.81 (-0), and separately by 2.86, decode to their final
# END; each linked alone by PSYLINK 2.74 wrote a .sym that agrees with every
# decoded record (1646 functions with their frame fields, 7380 blocks, 59100
# DEF and 32714 DEF2 records, 4026 of them with dimensions, and the line state
# at 44751 addresses from 18904 SLD_INC, 24993 SLD_ADD8, 8 SLD_ADD16, 6496
# SLD_SET and 244 SLD_FILE records).  Crafted objects show the sizes from the
# linker's side: PSYLINK decodes a following record after an SLD_INC with a
# 2-byte payload, an SLD_SET with 6 and an SLD_FILE with 8, and rejects the
# object as "not in PsyLink file format" when SLD_INC carries 7 bytes or SLD_SET
# 2.
#
# Any other opcode is refused.  None occurs in this project's objects, with or
# without -g, or in the SDK libraries.  GROUP (20) occurs in no input, so its
# layout is unproven.

LNK_END, LNK_BYTES, LNK_SWITCH, LNK_ZEROES, LNK_PATCH = 0, 2, 6, 8, 10
LNK_XDEF, LNK_XREF, LNK_SECTION, LNK_LOCAL, LNK_FILENAME = 12, 14, 16, 18, 28
LNK_PROCESSOR, LNK_XBSS = 46, 48
LNK_SLD_INC, LNK_SLD_ADD8, LNK_SLD_ADD16, LNK_SLD_SET, LNK_SLD_FILE, LNK_SLD_END = (
    50, 52, 54, 56, 58, 60,
)
LNK_FUNCTION, LNK_FUNCTION_END, LNK_BLOCK, LNK_BLOCK_END, LNK_DEF, LNK_DEF2 = (
    74, 76, 78, 80, 82, 84,
)
# Pseudo-opcode for the four-byte header and the zero padding between command
# segments: raw bytes with no fields.
LNK_RAW = -1
LNK_LINE_RECORDS = frozenset(
    (LNK_SLD_INC, LNK_SLD_ADD8, LNK_SLD_ADD16, LNK_SLD_SET, LNK_SLD_FILE)
)

LNK_EXPRESSION_LEAVES = {
    0: "VALUE", 2: "REF", 4: "SECTION_BASE", 12: "SECTION_START", 22: "SECTION_END",
}
LNK_EXPRESSION_OPERATORS = {44: "ADD", 46: "SUB", 50: "DIV", 54: "EXEC"}
_LNK_EXPRESSION_CODES = {
    name: code
    for code, name in {**LNK_EXPRESSION_LEAVES, **LNK_EXPRESSION_OPERATORS}.items()
}


class LnkFormatError(ValueError):
    """An object is not a well-formed LNK v2 object of the proven record layouts."""


@dataclass(frozen=True)
class LnkRecord:
    """One LNK record: its opcode, file offset, raw bytes and decoded fields."""

    opcode: int
    offset: int
    raw: bytes
    fields: dict


class _LnkReader:
    def __init__(self, data: bytes, offset: int):
        self.data = data
        self.offset = offset
        self.record_opcode = 0
        self.record_start = offset

    def take(self, size: int) -> bytes:
        end = self.offset + size
        if end > len(self.data):
            raise LnkFormatError(
                f"truncated LNK record 0x{self.record_opcode:02X} "
                f"at offset 0x{self.record_start:X}"
            )
        value = self.data[self.offset:end]
        self.offset = end
        return value

    def u8(self) -> int:
        return self.take(1)[0]

    def u16(self) -> int:
        return struct.unpack("<H", self.take(2))[0]

    def u32(self) -> int:
        return struct.unpack("<I", self.take(4))[0]

    def string(self) -> str:
        return self.take(self.u8()).decode("latin-1")

    def expression(self) -> list:
        code = self.u8()
        if code in LNK_EXPRESSION_LEAVES:
            return [LNK_EXPRESSION_LEAVES[code], self.u32() if code == 0 else self.u16()]
        if code in LNK_EXPRESSION_OPERATORS:
            return [LNK_EXPRESSION_OPERATORS[code], self.expression(), self.expression()]
        raise LnkFormatError(
            f"Unknown expression opcode {code} at offset {self.offset - 1}"
        )

    def fields(self, opcode: int) -> dict:
        if opcode == LNK_BYTES:
            size = self.u16()
            return {"size": size, "payload": self.take(size)}
        if opcode == LNK_SWITCH:
            return {"section": self.u16()}
        if opcode == LNK_ZEROES:
            return {"size": self.u32()}
        if opcode == LNK_PATCH:
            fields = {"type": self.u8(), "offset": self.u16()}
            fields["expr"] = self.expression()
            return fields
        if opcode == LNK_XDEF:
            fields = {"id": self.u16(), "section": self.u16(), "offset": self.u32()}
            fields["name"] = self.string()
            return fields
        if opcode == LNK_XREF:
            return {"id": self.u16(), "name": self.string()}
        if opcode == LNK_SECTION:
            fields = {"id": self.u16(), "group": self.u16(), "alignment": self.u8()}
            fields["name"] = self.string()
            return fields
        if opcode == LNK_LOCAL:
            return {"section": self.u16(), "offset": self.u32(), "name": self.string()}
        if opcode == LNK_FILENAME:
            return {"id": self.u16(), "name": self.string()}
        if opcode == LNK_PROCESSOR:
            return {"cpu": self.u8()}
        if opcode == LNK_XBSS:
            fields = {"id": self.u16(), "section": self.u16(), "size": self.u32()}
            fields["name"] = self.string()
            return fields
        if opcode in (LNK_SLD_INC, LNK_SLD_END):
            return {"offset": self.u16()}
        if opcode == LNK_SLD_ADD8:
            return {"offset": self.u16(), "value": self.u8()}
        if opcode == LNK_SLD_ADD16:
            return {"offset": self.u16(), "value": self.u16()}
        if opcode == LNK_SLD_SET:
            return {"offset": self.u16(), "line": self.u32()}
        if opcode == LNK_SLD_FILE:
            return {"offset": self.u16(), "line": self.u32(), "file": self.u16()}
        if opcode == LNK_FUNCTION:
            fields = {
                "section": self.u16(),
                "offset": self.u32(),
                "file": self.u16(),
                "line": self.u32(),
                "frame_register": self.u16(),
                "frame_size": self.u32(),
                "return_register": self.u16(),
                "mask": self.u32(),
                "mask_offset": self.u32(),
            }
            fields["name"] = self.string()
            return fields
        if opcode in (LNK_FUNCTION_END, LNK_BLOCK, LNK_BLOCK_END):
            return {"section": self.u16(), "offset": self.u32(), "line": self.u32()}
        if opcode in (LNK_DEF, LNK_DEF2):
            fields = {
                "section": self.u16(),
                "value": self.u32(),
                "class": self.u16(),
                "type": self.u16(),
                "size": self.u32(),
            }
            if opcode == LNK_DEF2:
                count = self.u16()
                fields["dimensions"] = [self.u32() for _ in range(count)]
                fields["tag"] = self.string()
            fields["name"] = self.string()
            return fields
        raise LnkFormatError(f"Unknown opcode {opcode} at offset {self.record_start}")


def encode_lnk_expression(expr) -> bytes:
    """Encode an expression tree in the shape ``tokenize_lnk`` decodes."""
    code = _LNK_EXPRESSION_CODES.get(expr[0])
    if code is None:
        raise LnkFormatError(f"unsupported LNK expression {expr!r}")
    if expr[0] == "VALUE":
        return bytes((code,)) + struct.pack("<I", int(expr[1]) & 0xFFFFFFFF)
    if expr[0] in LNK_EXPRESSION_LEAVES.values():
        return bytes((code,)) + struct.pack("<H", int(expr[1]))
    return bytes((code,)) + encode_lnk_expression(expr[1]) + encode_lnk_expression(expr[2])


def _next_lnk_command_segment(data: bytes, ptr: int) -> int | None:
    """Return the next concatenated command segment after an END record.

    ASPSX normally follows END with one padding byte and its non-LNK debug
    footer.  PAD and PHYSICS instead contain a second command segment before
    that footer; it starts with SWITCH and contains their linkage symbols.
    """
    while ptr < len(data) and data[ptr] == 0:
        ptr += 1
    if ptr < len(data) and data[ptr] == LNK_SWITCH:
        return ptr
    return None


def tokenize_lnk(data: bytes) -> tuple[list[LnkRecord], bytes]:
    """Split a Psy-Q LNK v2 object into records plus the bytes after its final END.

    The header and the zero padding between an END and a following command
    segment are ``LNK_RAW`` records, so the records joined with the trailer
    reproduce ``data``; the final END is the last record.  Record layouts and
    their evidence are listed above.
    """
    if data[:3] != b"LNK":
        raise LnkFormatError("Not a psyq object!")
    if len(data) < 4 or data[3] != 2:
        raise LnkFormatError(
            f"Unknown LNK version {data[3] if len(data) > 3 else 'missing'}"
        )
    records = [LnkRecord(LNK_RAW, 0, data[:4], {})]
    reader = _LnkReader(data, 4)
    while reader.offset < len(data):
        start = reader.offset
        opcode = data[start]
        reader.offset += 1
        reader.record_opcode = opcode
        reader.record_start = start
        if opcode == LNK_END:
            records.append(LnkRecord(LNK_END, start, data[start:reader.offset], {}))
            following = _next_lnk_command_segment(data, reader.offset)
            if following is None:
                return records, data[reader.offset:]
            if following > reader.offset:
                records.append(
                    LnkRecord(LNK_RAW, reader.offset, data[reader.offset:following], {})
                )
            reader.offset = following
            continue
        fields = reader.fields(opcode)
        records.append(LnkRecord(opcode, start, data[start:reader.offset], fields))
    raise LnkFormatError("LNK object has no final END record")


def parse_psyq_obj(data: bytes):
    """Parse a PSY-Q LNK v2 object and return its text plus sidecar metadata.

    The historical sidecar fields remain intact.  Version 2 additionally
    retains every section's logical contents and every relocation so the raw
    PSY-Q object can be translated or audited without discarding data.
    Records are read with ``tokenize_lnk``; a malformed object raises
    ``LnkFormatError``.
    """
    records, _trailer = tokenize_lnk(data)

    sections = {}
    current_section = None
    current_section_index = None
    text_data = bytearray()
    section_offsets = {}
    section_sizes = {}
    current_chunk_base = None
    current_chunk_section = None
    current_chunk_section_index = None
    symbols = {}
    text_relocations = []
    relocations = []
    section_groups = {}
    section_alignments = {}
    section_data = {}
    uninitialized_ranges = {}
    command_segments = 1
    final_end = len(records) - 1

    for position, record in enumerate(records):
        opcode = record.opcode
        fields = record.fields
        if opcode == LNK_END:
            if position == final_end:
                break
            current_section = None
            current_chunk_base = None
            current_chunk_section = None
            current_chunk_section_index = None
            command_segments += 1
        elif opcode in (LNK_BYTES, LNK_ZEROES):
            size = fields["size"]
            payload = fields["payload"] if opcode == LNK_BYTES else b"\x00" * size
            base = section_offsets.get(current_section, 0)
            current_chunk_base = base
            current_chunk_section = current_section
            current_chunk_section_index = current_section_index
            section_offsets[current_section] = base + size
            section_sizes[current_section] = section_offsets[current_section]
            section_data.setdefault(current_section_index, bytearray()).extend(payload)
            if current_section == ".text":
                text_data += payload
        elif opcode == LNK_SWITCH:
            current_section_index = fields["section"]
            current_section = sections.get(current_section_index, "")
        elif opcode == LNK_PATCH:
            if current_chunk_section_index is None or current_chunk_base is None:
                raise LnkFormatError(
                    "PATCH record without a preceding section-content record"
                )
            relocation = {
                "section": current_chunk_section_index,
                "type": fields["type"],
                "offset": current_chunk_base + fields["offset"],
                "expr": fields["expr"],
            }
            relocations.append(relocation)
            if current_chunk_section == ".text":
                text_relocations.append({
                    "type": fields["type"],
                    "offset": relocation["offset"],
                    "expr": fields["expr"],
                })
        elif opcode == LNK_XDEF:
            symbols[fields["id"]] = {
                "kind": "export",
                "name": fields["name"],
                "section": fields["section"],
                "offset": fields["offset"],
            }
        elif opcode == LNK_XREF:
            symbols[fields["id"]] = {"kind": "import", "name": fields["name"]}
        elif opcode == LNK_SECTION:
            si = fields["id"]
            sections[si] = fields["name"]
            section_groups[si] = fields["group"]
            section_alignments[si] = fields["alignment"]
            section_data.setdefault(si, bytearray())
        elif opcode == LNK_LOCAL:
            symbols[f"local:{len(symbols) + 1}"] = {
                "kind": "local",
                "name": fields["name"],
                "section": fields["section"],
                "offset": fields["offset"],
            }
        elif opcode == LNK_XBSS:
            sect_idx = fields["section"]
            size = fields["size"]
            name = sections.get(sect_idx, "")
            offset = section_offsets.get(name, 0)
            section_offsets[name] = offset + size
            section_sizes[name] = section_offsets[name]
            section_data.setdefault(sect_idx, bytearray()).extend(b"\x00" * size)
            uninitialized_ranges.setdefault(sect_idx, []).append({
                "offset": offset,
                "size": size,
                "symbol": fields["id"],
            })
            symbols[fields["id"]] = {
                "kind": "bss",
                "name": fields["name"],
                "section": sect_idx,
                "offset": offset,
                "size": size,
            }
        # FILENAME, PROCESSOR, line, function, block and definition records
        # carry nothing the sidecar keeps.

    sidecar = {
        "format_version": 2,
        "command_segments": command_segments,
        "sections": {
            str(index): {
                "name": name,
                "size": section_sizes.get(name, section_offsets.get(name, 0)),
                "group": section_groups.get(index, 0),
                "alignment": section_alignments.get(index, 0),
                "data_hex": bytes(section_data.get(index, b"")).hex(),
                "uninitialized_ranges": uninitialized_ranges.get(index, []),
            }
            for index, name in sections.items()
        },
        "symbols": {str(idx): entry for idx, entry in symbols.items()},
        "relocations": relocations,
        "text_relocations": text_relocations,
    }
    return bytes(text_data), sidecar


def _promote_lcomm_for_attribution(source: bytes) -> tuple[bytes, set[str]]:
    """Build a byte-identical-code shadow source with named local commons.

    ASPSX reduces a reference to ``.lcomm Local`` to a section-base expression,
    which loses the source symbol's identity when two allocation streams share
    the same object offset.  ``.comm`` uses the same small-data access form but
    retains a named REF relocation.  A second, non-production assembly can
    therefore recover the identity as long as its text and complete relocation
    shape remain identical to the real object.
    """
    names: set[str] = set()

    def replace(match: re.Match[bytes]) -> bytes:
        names.add(match.group(3).decode("latin-1"))
        return b"".join(
            (
                match.group(1),
                b".comm",
                match.group(2),
                match.group(3),
                match.group(4),
            )
        )

    return _LCOMM_ATTRIBUTION_RE.sub(replace, source), names


def _relocation_shape(relocation: dict) -> tuple[int | None, int, int]:
    section = relocation.get("section")
    return (
        int(section) if section is not None else None,
        int(relocation["type"]),
        int(relocation["offset"]),
    )


def _is_section_base_plus_value(expr: object) -> bool:
    return (
        isinstance(expr, list)
        and len(expr) == 3
        and expr[0] == "ADD"
        and isinstance(expr[1], list)
        and len(expr[1]) == 2
        and expr[1][0] == "SECTION_BASE"
        and isinstance(expr[2], list)
        and len(expr[2]) == 2
        and expr[2][0] == "VALUE"
    )


def _annotate_local_common_relocations(
    sidecar: dict,
    attribution_sidecar: dict,
    promoted_names: set[str],
) -> bool:
    """Attach source identities only after an independent exact-shape proof.

    The shadow object's symbol offsets are deliberately irrelevant: changing
    local commons to named commons can change allocation order.  We accept only
    the REF name, and only when text bytes plus every relocation's section,
    type, offset, and order are unchanged.
    """
    if not promoted_names:
        return False

    def text_payload(candidate: dict) -> tuple[int, str] | None:
        matches = [
            section
            for section in candidate.get("sections", {}).values()
            if section.get("name") == ".text"
        ]
        if len(matches) != 1:
            return None
        return int(matches[0].get("size", -1)), matches[0].get("data_hex", "")

    if text_payload(sidecar) != text_payload(attribution_sidecar):
        return False

    list_names = ("relocations", "text_relocations")
    for list_name in list_names:
        original = sidecar.get(list_name, [])
        attributed = attribution_sidecar.get(list_name, [])
        if len(original) != len(attributed):
            return False
        if [_relocation_shape(item) for item in original] != [
            _relocation_shape(item) for item in attributed
        ]:
            return False

    original_local_names = {
        symbol.get("name")
        for symbol in sidecar.get("symbols", {}).values()
        if symbol.get("kind") == "local"
    }
    eligible_names = promoted_names & original_local_names
    annotations: dict[str, list[tuple[int, str]]] = {
        name: [] for name in list_names
    }

    for list_name in list_names:
        original = sidecar.get(list_name, [])
        attributed = attribution_sidecar.get(list_name, [])
        for index, (real_relocation, named_relocation) in enumerate(
            zip(original, attributed)
        ):
            if not _is_section_base_plus_value(real_relocation.get("expr")):
                continue
            named_expr = named_relocation.get("expr")
            if not (
                isinstance(named_expr, list)
                and len(named_expr) == 2
                and named_expr[0] == "REF"
            ):
                continue
            symbol = attribution_sidecar.get("symbols", {}).get(
                str(named_expr[1])
            )
            source_name = symbol.get("name") if symbol else None
            if source_name in eligible_names:
                annotations[list_name].append((index, source_name))

    for list_name, entries in annotations.items():
        for index, source_name in entries:
            sidecar[list_name][index]["source_symbol"] = source_name

    attributed_count = len(annotations["relocations"])
    sidecar["local_common_attribution"] = {
        "verified": True,
        "symbols": sorted(eligible_names),
        "relocations": attributed_count,
    }
    return True


def write_gte_commands(obj_file: Path, runner: PsyqRunner, timing: bool = False) -> None:
    """Let Sony's DMPSX replace INLINE_C.H's marks in the object with GTE commands."""
    phase_start = time.perf_counter()
    proc = run_bounded(runner.argv(DMPSX, obj_file, "-b"))
    _timing_log(timing, "dmpsx", phase_start)
    if proc.killed or proc.returncode != 0:
        print(f"DMPSX failed: {proc.describe_kill() or proc.text()}", file=sys.stderr)
        sys.exit(1)


def prepare_and_assemble_aspsx(
    input_s: Path,
    gp_size: int,
    tmpdir: Path,
    timing: bool = False,
    runner: PsyqRunner | None = None,
    gte_marks: bool = False,
):
    """Prepare assembly for ASPSX and assemble. Returns (text_bytes, obj_path, sidecar).

    ``gte_marks`` says that the assembly comes from C++, where INLINE_C.H
    writes marks for the GTE commands; DMPSX then puts the commands in their
    place in the object.
    """
    runner = runner or select_psyq_runner()
    prepared = tmpdir / "prepared.s"
    obj_file = tmpdir / "prepared.obj"

    # Run prepare_for_aspsx.py
    phase_start = time.perf_counter()
    prep_result = subprocess.run(
        [sys.executable, str(PREPARE_SCRIPT), str(input_s), str(prepared)],
        capture_output=True
    )
    _timing_log(timing, "prepare_for_aspsx", phase_start)
    if prep_result.returncode != 0:
        print(f"prepare_for_aspsx failed: {prep_result.stderr.decode()}", file=sys.stderr)
        sys.exit(1)

    # Run ASPSX
    cmd = runner.argv(
        ASPSX_EXE,
        *ASPSX_OPTIONS,
        f"-G{gp_size}",
        "-o",
        obj_file,
        prepared,
    )
    phase_start = time.perf_counter()
    proc = run_bounded(cmd)
    _timing_log(timing, "aspsx assemble", phase_start)

    if proc.killed or not obj_file.exists():
        stdout = proc.stdout.decode('utf-8', errors='replace')
        stderr = proc.stderr.decode('utf-8', errors='replace')
        reason = f" ({proc.describe_kill()})" if proc.killed else ""
        print(f"ASPSX failed{reason}.\nstdout: {stdout}\nstderr: {stderr}", file=sys.stderr)
        sys.exit(1)

    if gte_marks:
        write_gte_commands(obj_file, runner, timing)

    text_data, sidecar = parse_psyq_obj(obj_file.read_bytes())

    # ASPSX deliberately encodes local-common references as section-relative
    # expressions.  Recover their source identities from a separate shadow
    # assembly without changing the object that is linked.
    attribution_source, promoted_names = _promote_lcomm_for_attribution(
        prepared.read_bytes()
    )
    if promoted_names:
        attribution_file = tmpdir / "prepared-local-common-attribution.s"
        attribution_obj = tmpdir / "prepared-local-common-attribution.obj"
        attribution_file.write_bytes(attribution_source)
        attribution_cmd = runner.argv(
            ASPSX_EXE,
            *ASPSX_OPTIONS,
            f"-G{gp_size}",
            "-o",
            attribution_obj,
            attribution_file,
        )
        phase_start = time.perf_counter()
        attribution_proc = run_bounded(attribution_cmd)
        _timing_log(timing, "local-common attribution", phase_start)
        if attribution_proc.killed:
            print(
                f"ASPSX local-common attribution run {attribution_proc.describe_kill()}.",
                file=sys.stderr,
            )
            sys.exit(1)
        if attribution_proc.returncode == 0 and attribution_obj.exists():
            # The proof compares both objects' text, so both hold the commands.
            if gte_marks:
                write_gte_commands(attribution_obj, runner, timing)
            try:
                _, attribution_sidecar = parse_psyq_obj(
                    attribution_obj.read_bytes()
                )
            except (Exception, ValueError):
                attribution_sidecar = None
            if attribution_sidecar is not None:
                _annotate_local_common_relocations(
                    sidecar,
                    attribution_sidecar,
                    promoted_names,
                )
    return text_data, obj_file, sidecar


def text_symbols(sidecar: dict) -> list[tuple[str, int, bool]]:
    """Read function offsets directly from ASPSX XDEF and LOCAL records.

    The comparison ELF contains the original unlinked text. Resolving
    imports is unnecessary and would introduce unrelated symbol addresses.
    Keep external definitions in preference to same-named private labels.
    """
    sections = sidecar["sections"]
    exports = {}
    locals_ = set()
    for symbol in sidecar["symbols"].values():
        kind = symbol["kind"]
        if kind not in ("export", "local"):
            continue
        section = sections[str(symbol["section"])]
        if section["name"] != ".text":
            continue
        name = symbol["name"]
        offset = symbol["offset"]
        if not name or not 0 <= offset <= section["size"]:
            raise LnkFormatError(f"invalid text definition {name!r} at {offset}")
        # A label immediately after the last instruction is a legal end marker.
        if offset == section["size"]:
            continue
        if kind == "export":
            if name in exports and exports[name] != offset:
                raise LnkFormatError(f"conflicting text exports for {name!r}")
            exports[name] = offset
        else:
            locals_.add((name, offset))

    rows = [(name, offset, True) for name, offset in exports.items()]
    rows.extend((name, offset, False) for name, offset in locals_ if name not in exports)
    return sorted(rows, key=lambda row: (row[1], row[0]))


def build_elf(text_data: bytes, symbols, output_path: Path):
    """Build a minimal ELF32-MIPS .o with .text section and symbol table.

    symbols: list of (name, offset, is_global)
    """
    # Build section name string table
    shstrtab = b'\x00'
    text_name_idx = len(shstrtab)
    shstrtab += b'.text\x00'
    symtab_name_idx = len(shstrtab)
    shstrtab += b'.symtab\x00'
    strtab_name_idx = len(shstrtab)
    shstrtab += b'.strtab\x00'
    shstrtab_name_idx = len(shstrtab)
    shstrtab += b'.shstrtab\x00'

    # Build symbol table
    STB_LOCAL = 0
    STB_GLOBAL = 1
    STT_FUNC = 2

    sym_entries = [struct.pack('<IIIBBH', 0, 0, 0, 0, 0, 0)]  # null
    sym_strtab = b'\x00'

    local_syms = [(n, o, g) for n, o, g in symbols if not g]
    global_syms = [(n, o, g) for n, o, g in symbols if g]

    for name, offset, _ in local_syms:
        name_idx = len(sym_strtab)
        sym_strtab += name.encode('ascii') + b'\x00'
        info = (STB_LOCAL << 4) | STT_FUNC
        sym_entries.append(struct.pack('<IIIBBH', name_idx, offset, 0, info, 0, 1))

    first_global = len(sym_entries)

    for name, offset, _ in global_syms:
        name_idx = len(sym_strtab)
        sym_strtab += name.encode('ascii') + b'\x00'
        info = (STB_GLOBAL << 4) | STT_FUNC
        sym_entries.append(struct.pack('<IIIBBH', name_idx, offset, 0, info, 0, 1))

    symtab_data = b''.join(sym_entries)

    # Layout
    elf_header_size = 52
    sh_entry_size = 40
    num_sections = 5

    text_offset = elf_header_size
    symtab_offset = (text_offset + len(text_data) + 3) & ~3
    strtab_offset = symtab_offset + len(symtab_data)
    shstrtab_offset = strtab_offset + len(sym_strtab)
    sh_offset = (shstrtab_offset + len(shstrtab) + 3) & ~3

    # Build ELF
    elf = bytearray()
    # ELF header
    elf += b'\x7fELF'
    elf += bytes([1, 1, 1, 0])  # 32-bit, LE, version, OS/ABI
    elf += b'\x00' * 8
    elf += struct.pack('<H', 1)   # ET_REL
    elf += struct.pack('<H', 8)   # EM_MIPS
    elf += struct.pack('<I', 1)   # version
    elf += struct.pack('<I', 0)   # entry
    elf += struct.pack('<I', 0)   # phoff
    elf += struct.pack('<I', sh_offset)
    elf += struct.pack('<I', 0x1000)  # flags (MIPS R3000)
    elf += struct.pack('<H', elf_header_size)
    elf += struct.pack('<H', 0)   # phentsize
    elf += struct.pack('<H', 0)   # phnum
    elf += struct.pack('<H', sh_entry_size)
    elf += struct.pack('<H', num_sections)
    elf += struct.pack('<H', 4)   # shstrndx

    # .text
    elf += text_data
    while len(elf) < symtab_offset:
        elf += b'\x00'

    # .symtab
    elf += symtab_data

    # .strtab
    elf += sym_strtab

    # .shstrtab
    elf += shstrtab

    while len(elf) < sh_offset:
        elf += b'\x00'

    # Section headers
    # [0] NULL
    elf += b'\x00' * sh_entry_size

    # [1] .text
    elf += struct.pack('<IIIIIIIIII',
        text_name_idx, 1, 6, 0, text_offset, len(text_data), 0, 0, 4, 0)

    # [2] .symtab
    elf += struct.pack('<IIIIIIIIII',
        symtab_name_idx, 2, 0, 0, symtab_offset, len(symtab_data), 3, first_global, 4, 16)

    # [3] .strtab
    elf += struct.pack('<IIIIIIIIII',
        strtab_name_idx, 3, 0, 0, strtab_offset, len(sym_strtab), 0, 0, 1, 0)

    # [4] .shstrtab
    elf += struct.pack('<IIIIIIIIII',
        shstrtab_name_idx, 3, 0, 0, shstrtab_offset, len(shstrtab), 0, 0, 1, 0)

    output_path.write_bytes(bytes(elf))


def _sibling_temp(path: Path, purpose: str) -> Path:
    """Create a uniquely named temporary file on the destination filesystem."""
    path.parent.mkdir(parents=True, exist_ok=True)
    descriptor, name = tempfile.mkstemp(
        prefix=f".{path.name}.",
        suffix=f".{purpose}.tmp",
        dir=path.parent,
    )
    os.close(descriptor)
    return Path(name)


def _remove_if_present(path: Path | None) -> None:
    if path is None:
        return
    try:
        path.unlink()
    except FileNotFoundError:
        pass


def _atomic_copy(source: Path, destination: Path) -> None:
    """Copy one file completely before atomically replacing its destination."""
    temporary = _sibling_temp(destination, "copy")
    try:
        shutil.copy2(source, temporary)
        os.replace(temporary, destination)
    finally:
        _remove_if_present(temporary)


def _publish_elf_and_sidecar(
    text_data: bytes,
    symbols,
    sidecar: dict,
    output_path: Path,
) -> None:
    """Stage and atomically promote a compatible ELF and metadata sidecar.

    The sidecar is promoted first and the ELF last, making the ELF rename the
    commit point for consumers.  A caught failure between the two promotions
    restores the previous sidecar.  All staging and rollback files live beside
    their destinations so each rename remains filesystem-atomic.
    """
    sidecar_path = output_path.with_suffix(output_path.suffix + ".psyq.json")
    elf_temp = _sibling_temp(output_path, "elf")
    sidecar_temp = _sibling_temp(sidecar_path, "sidecar")
    sidecar_backup = None
    sidecar_promoted = False

    try:
        build_elf(text_data, symbols, elf_temp)
        sidecar_temp.write_text(
            json.dumps(sidecar, indent=2, sort_keys=True),
            encoding="utf-8",
        )

        # mkstemp deliberately creates mode 0600. Preserve an existing
        # destination's mode, or use the ordinary repository file mode.
        output_mode = (
            output_path.stat().st_mode & 0o777 if output_path.exists() else 0o644
        )
        sidecar_mode = (
            sidecar_path.stat().st_mode & 0o777 if sidecar_path.exists() else 0o644
        )
        elf_temp.chmod(output_mode)
        sidecar_temp.chmod(sidecar_mode)

        if sidecar_path.exists():
            sidecar_backup = _sibling_temp(sidecar_path, "rollback")
            shutil.copy2(sidecar_path, sidecar_backup)

        os.replace(sidecar_temp, sidecar_path)
        sidecar_promoted = True
        os.replace(elf_temp, output_path)
    except BaseException:
        if sidecar_promoted:
            if sidecar_backup is not None:
                os.replace(sidecar_backup, sidecar_path)
                sidecar_backup = None
            else:
                _remove_if_present(sidecar_path)
        raise
    finally:
        _remove_if_present(elf_temp)
        _remove_if_present(sidecar_temp)
        _remove_if_present(sidecar_backup)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Assemble with ASPSX and produce a comparison ELF")
    parser.add_argument("input", help="Input .s file (compiler output or hand-written assembly)")
    parser.add_argument("output", help="Output .o file (ELF with ASPSX .text)")
    parser.add_argument(
        "--gp",
        type=int,
        help=(
            "small-data threshold for ASPSX "
            "(default: THPS2_GP_SIZE from tools/tu_compiler_flags.sh)"
        ),
    )
    parser.add_argument(
        "--psyq-obj",
        help="Also preserve the real ASPSX LNK v2 object at this path",
    )
    parser.add_argument(
        "--runner",
        metavar="COMMAND",
        help=(
            "host command for Psy-Q executables (default: $PSYQ_RUNNER, "
            "executable toolchain/wibo, then $WINE/wine)"
        ),
    )
    parser.add_argument(
        "--gte-marks",
        action="store_true",
        help="the input is compiled C++: run DMPSX, which puts the GTE commands in the place of INLINE_C.H's marks",
    )
    parser.add_argument("--timing", action="store_true", help="Emit per-phase timings to stderr")
    return parser


def main(argv: list[str] | None = None):
    parser = build_parser()
    args = parser.parse_args(argv)

    try:
        runner = select_psyq_runner(args.runner)
    except RunnerConfigurationError as exc:
        parser.error(str(exc))

    input_path = Path(args.input)
    output_path = Path(args.output)
    gp_size = args.gp if args.gp is not None else profile_gp_size()

    with tempfile.TemporaryDirectory() as tmpdir:
        tmpdir = Path(tmpdir)

        # Step 1: Assemble with ASPSX to get correct .text bytes + .obj
        aspsx_text, obj_file, sidecar = prepare_and_assemble_aspsx(
            input_path,
            gp_size,
            tmpdir,
            timing=args.timing,
            runner=runner,
            gte_marks=args.gte_marks,
        )

        # The canonical native object and the ELF share the same text offsets.
        symbols = text_symbols(sidecar)
        if args.psyq_obj:
            psyq_output = Path(args.psyq_obj)
            _atomic_copy(obj_file, psyq_output)

        phase_start = time.perf_counter()
        _publish_elf_and_sidecar(aspsx_text, symbols, sidecar, output_path)
        _timing_log(args.timing, "build elf", phase_start)


if __name__ == "__main__":
    main()
