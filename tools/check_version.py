#!/usr/bin/env python3
"""Check that all files have the same version of CLEED.

python tools/check_version.py            all files agree with the file VERSION
python tools/check_version.py 1.2.3      and this is the version

CMake, Conan and the package for Python read the file VERSION. vcpkg needs its own copy.
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PORT = "packaging/vcpkg/cleed/vcpkg.json"


def errors(root, wanted=None):
    version = (root / "VERSION").read_text(encoding="utf-8").strip()
    found = []
    if not re.fullmatch(r"\d+\.\d+\.\d+(-(alpha|beta|rc)\.\d+)?", version):
        found.append(f"VERSION: {version} is not like 1.2.3 or 1.2.3-rc.1")
    if wanted not in (None, version):
        found.append(f"VERSION: {version}, not {wanted}")
    port = json.loads((root / PORT).read_text(encoding="utf-8"))["version-semver"]
    if port != version:
        found.append(f"{PORT}: {port}, not {version}")
    return found


if __name__ == "__main__":
    if len(sys.argv) > 2:
        sys.exit(__doc__)
    sys.exit("\n".join(errors(ROOT, *sys.argv[1:])) or None)
