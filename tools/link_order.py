#!/usr/bin/env python3
"""Print the objects of the link, in order, one path a line.

    python3 tools/link_order.py [--object-dir DIR]

link_order.txt has the order of the units. SLINK places them as they are listed.
It ends with an error if a unit has no object, or an object no unit.
"""

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIST = Path(__file__).resolve().with_name("link_order.txt")


def units(text: str) -> list[str]:
    """The names in the list, without its comments."""

    return [name for line in text.splitlines() if (name := line.partition("#")[0].strip())]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--object-dir", type=Path, default=ROOT / "output/psyq_obj")
    directory = parser.parse_args().object_dir

    names = units(LIST.read_text(encoding="utf-8"))
    built = {path.stem for path in directory.glob("*.obj")}
    if len(names) != len(set(names)):
        sys.exit(f"ERROR: {LIST.name} names a unit twice")
    if missing := [name for name in names if name not in built]:
        sys.exit(f"ERROR: no object for {', '.join(missing)}")
    if extra := sorted(built - set(names)):
        sys.exit(f"ERROR: {LIST.name} does not name {', '.join(extra)}. If its source is gone, run bash build.sh --clean.")
    print(*(directory / f"{name}.obj" for name in names), sep="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
