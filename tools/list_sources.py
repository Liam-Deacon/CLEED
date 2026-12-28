#!/usr/bin/env python3
"""List our own C and C++ files of a build for cppcheck and clang-tidy, without the code of other authors.

python tools/list_sources.py <build folder>    (configured with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
"""

import json
import sys
from pathlib import Path

build = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parent.parent
commands = [
    entry for entry in json.loads((build / "compile_commands.json").read_text())
    if root in Path(entry["file"]).parents and build not in Path(entry["file"]).parents
    and "contrib" not in Path(entry["file"]).parts
]
programs = sorted({entry["file"] for entry in commands if root / "src" in Path(entry["file"]).parents})
if not programs:
    sys.exit("no source files in compile_commands.json")
(build / "cppcheck.json").write_text(json.dumps(commands))
(build / "clang-tidy.txt").write_text("\n".join(programs) + "\n")
print(f"{len(commands)} files for cppcheck, {len(programs)} for clang-tidy")
