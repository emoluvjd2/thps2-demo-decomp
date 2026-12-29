#!/usr/bin/env python3
"""List one translation unit's transitive compile dependencies.

The canonical build preprocesses with ``canonical_compiler.preprocessor``, the
project ``src`` root, and the validated Psy-Q 4.6 SDK include view. Asking that same preprocessor for
a make-style dependency rule keeps incremental object validation aligned with
the actual include graph. SDK-view symlinks are resolved back to the verbatim
user-supplied headers so changes to those external inputs invalidate caches.
"""

from __future__ import annotations

import argparse
import os
import shlex
import subprocess
import sys
from pathlib import Path

from canonical_compiler import preprocessor
from psyq_sdk_headers import PsyqSdkHeaderError, checked_sdk_layout


class DependencyDiscoveryError(RuntimeError):
    """The preprocessor could not produce a trustworthy dependency rule."""


def parse_make_dependencies(output: str, cwd: Path) -> set[Path]:
    """Parse a preprocessor ``-MM`` rule into resolved dependency paths."""
    flattened = output.replace("\\\r\n", " ").replace("\\\n", " ")
    _, separator, dependency_text = flattened.partition(":")
    if not separator:
        raise DependencyDiscoveryError("preprocessor output has no make rule")

    try:
        tokens = shlex.split(dependency_text)
    except ValueError as exc:
        raise DependencyDiscoveryError(
            f"cannot parse preprocessor dependency rule: {exc}"
        ) from exc

    if not tokens:
        raise DependencyDiscoveryError("preprocessor dependency rule is empty")

    dependencies: set[Path] = set()
    for token in tokens:
        dependency = Path(token)
        if not dependency.is_absolute():
            dependency = cwd / dependency
        dependencies.add(dependency.resolve())
    return dependencies


def transitive_compile_dependencies(
    source: Path,
    src_dir: Path,
) -> tuple[Path, ...]:
    """Return all transitive project and validated SDK header dependencies."""
    source = source.resolve()
    src_dir = src_dir.resolve()
    project_root = src_dir.parent

    try:
        source.relative_to(src_dir)
    except ValueError as exc:
        raise DependencyDiscoveryError(
            f"source is outside src directory: {source}"
        ) from exc

    try:
        sdk = checked_sdk_layout(project_root=project_root)
    except PsyqSdkHeaderError as exc:
        raise DependencyDiscoveryError(f"Psy-Q SDK validation failed: {exc}") from exc

    command = preprocessor(source)
    try:
        result = subprocess.run(
            [
                *command,
                "-MM",
                f"-I{src_dir}",
                f"-I{sdk.include_root}",
                os.fspath(source),
            ],
            cwd=project_root,
            capture_output=True,
            text=True,
            check=False,
        )
    except OSError as exc:
        raise DependencyDiscoveryError(
            f"cannot run dependency preprocessor {command[0]}: {exc}"
        ) from exc

    if result.returncode != 0:
        detail = result.stderr.strip() or result.stdout.strip()
        if detail:
            raise DependencyDiscoveryError(
                f"preprocessor dependency scan failed: {detail}"
            )
        raise DependencyDiscoveryError(
            f"preprocessor dependency scan exited {result.returncode}"
        )

    dependencies = parse_make_dependencies(result.stdout, project_root)
    dependencies.add(source)

    compile_dependencies: set[Path] = set()
    for dependency in dependencies:
        owned = False
        for owned_root in (src_dir, sdk.source_root):
            try:
                dependency.relative_to(owned_root)
            except ValueError:
                continue
            owned = True
            break
        if owned:
            compile_dependencies.add(dependency)
            continue
        raise DependencyDiscoveryError(
            f"preprocessor reported an unowned external dependency: {dependency}"
        )

    if source not in compile_dependencies:
        raise DependencyDiscoveryError(
            f"preprocessor rule omitted source translation unit: {source}"
        )

    return tuple(sorted(compile_dependencies, key=os.fspath))


def transitive_project_dependencies(
    source: Path,
    src_dir: Path,
) -> tuple[Path, ...]:
    """Compatibility name for the now SDK-aware dependency discovery API."""
    return transitive_compile_dependencies(source, src_dir)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="list one TU's transitive project and Psy-Q SDK dependencies"
    )
    parser.add_argument("source", type=Path, help="translation unit source")
    parser.add_argument(
        "--src-dir",
        type=Path,
        required=True,
        help="project source/include root",
    )
    parser.add_argument(
        "--null",
        action="store_true",
        help="terminate paths with NUL instead of newline",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        dependencies = transitive_compile_dependencies(
            args.source,
            args.src_dir,
        )
    except DependencyDiscoveryError as exc:
        parser.exit(1, f"dependency discovery failed: {exc}\n")

    separator = "\0" if args.null else "\n"
    sys.stdout.write(separator.join(os.fspath(path) for path in dependencies))
    sys.stdout.write(separator)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
