#!/usr/bin/env python3
"""
Guard against re-introducing non-redistributable legacy code markers.

This is intentionally conservative and only scans the current source tree:
  - src/

Upper and lower case letters are not distinguished, and line breaks within a
marker are ignored.
"""

from __future__ import annotations

import os
import re
import sys
from pathlib import Path


BANNED_MARKERS = (
    r"numerical[\W_]+recipes",
    r"num\.?\s*rec(ipes)?\b",
    r"\bnrutil\b",
    r"\bNR\s+eq",
    # names of its variables and functions
    r"\b(ncom|pcom|xicom|nrfunc|nrerror|f1dim|mnbrak|ludcmp|lubksb|etemp)\b",
)


def iter_source_files(root: Path) -> list[Path]:
    paths: list[Path] = []
    for path in sorted((root / "src").rglob("*")):
        if path.is_file():
            paths.append(path)
    return paths


def main() -> int:
    repo_root = Path(os.getcwd()).resolve()

    failures: list[str] = []

    for path in iter_source_files(repo_root):
        rel = path.relative_to(repo_root).as_posix()

        # Disallow legacy NR-prefixed file naming in the source tree.
        if path.name.startswith("nrr"):
            failures.append(f"{rel}: forbidden legacy filename prefix 'nrr'")
            continue

        try:
            text = path.read_text(encoding="utf-8", errors="ignore")
        except OSError as exc:
            failures.append(f"{rel}: failed to read ({exc})")
            continue

        for marker in BANNED_MARKERS:
            match = re.search(marker, text, re.IGNORECASE)
            if match:
                line = text.count("\n", 0, match.start()) + 1
                failures.append(f"{rel}:{line}: contains banned marker {match.group()!r}")

    if failures:
        sys.stderr.write("NR guard failed:\n")
        for item in failures:
            sys.stderr.write(f"  - {item}\n")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

