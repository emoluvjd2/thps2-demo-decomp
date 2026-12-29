#!/usr/bin/env python3
"""
prepare_for_aspsx.py — Give cc1plus assembly output the line endings ASPSX.EXE needs.

ASPSX is a Windows program and reads CRLF lines. Nothing else is changed: every
instruction and declaration reaches ASPSX where and as the compiler wrote it.
Declarations ASPSX would misread are rejected rather than reinterpreted, and so
is any .extern for a label the unit defines: ASPSX would import the name instead
of exporting the label.

Usage:
    python3 prepare_for_aspsx.py input.s output.s
    python3 prepare_for_aspsx.py < input.s > output.s
"""

import argparse
import re
import sys


LABEL_RE = re.compile(r'^\s*([\w.]+):(?:\s*(?:#.*)?)?$')
EXTERN_RE = re.compile(
    r'^[ \t]*\.extern[ \t]+([A-Za-z_.][A-Za-z0-9_.]*)[ \t]*,[ \t]*'
    r'(0|[1-9][0-9]*)[ \t]*(?:#[^\r\n]*)?$'
)
EXTERN_EVENT_RE = re.compile(r'(?<![A-Za-z0-9_.$])\.extern\b', re.IGNORECASE)


def _unquoted_asm_code(line):
    """Expose directive tokens without interpreting quoted payloads/comments."""
    visible = []
    quote = None
    escaped = False
    for character in line:
        if quote is not None:
            visible.append(' ')
            if escaped:
                escaped = False
            elif character == '\\':
                escaped = True
            elif character == quote:
                quote = None
        elif character == '#':
            break
        elif character in ('"', "'"):
            quote = character
            visible.append(' ')
        else:
            visible.append(character)
    return ''.join(visible), quote is None


def _validate_extern_declarations(lines):
    """Reject external declarations ASPSX would misread.

    Only complete physical lines with a named symbol and decimal size are
    accepted, outside conditional, macro, include and continued-line scope, so
    the same-unit check can neither misread an expression, a second statement,
    nor a label assembled under another condition. Equal redeclarations reach
    ASPSX in encounter order. Conflicting sizes, and an .extern for any name
    the unit also declares with .lcomm or .comm, are rejected: ASPSX would
    replace the unit's own storage with an import or a second allocation, and
    nothing here reconciles them.
    """
    declarations = {}
    visible_lines = []
    unsafe_context = []
    for number, line in enumerate(lines, 1):
        physical = line.rstrip('\r\n')
        code, closed = _unquoted_asm_code(physical)
        visible_lines.append((number, code))
        if '\r' in physical or '\n' in physical or not closed:
            unsafe_context.append(number)
            if EXTERN_EVENT_RE.search(physical):
                raise ValueError(f'line {number}: ambiguous physical .extern line')
        if EXTERN_EVENT_RE.search(code):
            declaration = EXTERN_RE.fullmatch(physical)
            if declaration is None:
                raise ValueError(f'line {number}: unsupported .extern declaration')
            name, size_text = declaration.groups()
            size = int(size_text)
            if size > 0x7fffffff:
                raise ValueError(f'line {number}: .extern size is outside the supported range')
            if name in declarations and declarations[name] != size:
                raise ValueError(f'line {number}: conflicting .extern sizes for {name}')
            declarations[name] = size
        if code.rstrip().endswith('\\') or any(marker in code for marker in ('/*', '*/', '//')):
            unsafe_context.append(number)
        for statement in code.split(';'):
            statement = re.sub(r'^(?:[\w.$]+[ \t]*:[ \t]*)+', '', statement.strip())
            if re.match(
                r'^\.(?:include|if\w*|else\w*|endif|macro|endm|exitm|rept|irp|irpc|endr|equ|equiv|eqv)\b',
                statement, re.IGNORECASE,
            ):
                unsafe_context.append(number)
            if re.match(r'^\.set\b', statement, re.IGNORECASE) and not re.fullmatch(
                r'\.set[ \t]+(?:at|noat|reorder|noreorder|macro|nomacro)', statement
            ):
                unsafe_context.append(number)
            if re.match(r'^[A-Za-z_.$][A-Za-z0-9_.$]*[ \t]*=', statement):
                unsafe_context.append(number)
    if declarations and unsafe_context:
        raise ValueError(f'line {unsafe_context[0]}: ambiguous assembler scope around .extern declarations')
    for number, code in visible_lines:
        for statement in code.split(';'):
            statement = re.sub(r'^(?:[\w.$]+[ \t]*:[ \t]*)+', '', statement.strip())
            common = re.match(
                r'^\.(?:lcomm|comm)[ \t]+([A-Za-z_.][A-Za-z0-9_.]*)(?![A-Za-z0-9_.])',
                statement, re.IGNORECASE,
            )
            if common is not None and common.group(1) in declarations:
                raise ValueError(f'line {number}: conflicting common/.extern declaration for {common.group(1)}')


def prepare_for_aspsx(lines):
    """The lines without their endings, once the declarations have been checked."""
    _validate_extern_declarations(lines)
    defined_symbols = {
        match.group(1)
        for line in lines
        if (match := LABEL_RE.match(line.rstrip('\n').rstrip('\r')))
    }
    result = []

    for number, line in enumerate(lines, 1):
        stripped = line.rstrip('\n').rstrip('\r')
        declaration = EXTERN_RE.fullmatch(stripped)
        if declaration and declaration.group(1) in defined_symbols:
            name, size_text = declaration.groups()
            raise ValueError(
                f'line {number}: .extern {name}, {size_text} redeclares a label '
                'this unit defines'
            )
        result.append(stripped)

    return result


def main():
    parser = argparse.ArgumentParser(description='Prepare assembly for ASPSX')
    parser.add_argument('input', nargs='?', help='Input .s file (default: stdin)')
    parser.add_argument('output', nargs='?', help='Output .s file (default: stdout)')
    args = parser.parse_args()

    if args.input:
        with open(args.input, 'r') as f:
            lines = f.readlines()
    else:
        lines = sys.stdin.readlines()

    try:
        result = prepare_for_aspsx(lines)
    except ValueError as error:
        parser.error(str(error))

    if args.output:
        with open(args.output, 'w', newline='') as f:
            for line in result:
                f.write(line + '\r\n')
    else:
        # Write to stdout with CRLF
        out = sys.stdout.buffer if hasattr(sys.stdout, 'buffer') else sys.stdout
        for line in result:
            out.write((line + '\r\n').encode('utf-8'))


if __name__ == '__main__':
    main()
