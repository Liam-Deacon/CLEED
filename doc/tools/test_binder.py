"""Check the Binder files and notebook links offline with Python 3.11+, PyYAML and packaging."""

import ast
import json
import os
import re
import subprocess
import sys
import tomllib
from pathlib import Path
from urllib.parse import quote

import yaml
from packaging.requirements import Requirement
from packaging.specifiers import SpecifierSet
from packaging.version import Version

ROOT = Path(__file__).resolve().parents[2]
BINDER = ROOT / ".binder"
NOTEBOOKS = sorted((ROOT / "examples/notebooks").glob("*.ipynb"))
BADGE = "https://mybinder.org/badge_logo.svg"
LAUNCH = "https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath="


def _imports(path):
    for cell in json.loads(path.read_text(encoding="utf-8"))["cells"]:
        if cell["cell_type"] == "code":
            for node in ast.walk(ast.parse("".join(cell["source"]))):
                if isinstance(node, ast.Import):
                    for name in node.names:
                        yield name.name.split(".")[0]
                elif isinstance(node, ast.ImportFrom):
                    yield node.module.split(".")[0]


def test_environment():
    """Check the notebook imports and pins against the local package and each other."""
    project = tomllib.loads((ROOT / "pyproject.toml").read_text())["project"]
    environment = yaml.safe_load((BINDER / "environment.yml").read_text())
    python, pip, packages = environment["dependencies"]
    assert pip == "pip" and python.startswith("python=")
    version = Version(python.removeprefix("python="))
    assert len(version.release) == 2  # An exact version replaces all of Jupyter in the image and fails.
    assert version in SpecifierSet(project["requires-python"])
    assert version >= Version("3.13")  # PYTHON_CPU_COUNT in start
    pins = {}
    for line in packages["pip"]:
        name, value = line.split("==")
        assert name not in pins and name.lower() != project["name"]
        pins[name] = Version(value)
    for line in project["dependencies"]:
        requirement = Requirement(line)
        assert pins[requirement.name] in requirement.specifier
    assert pins["numpy"] >= Version("1.25")  # required by Matplotlib 3.11.2
    for path in NOTEBOOKS:
        missing = set(_imports(path)) - sys.stdlib_module_names - pins.keys() - {project["name"]}
        assert not missing, (path, missing)


def test_inputs():
    """Check the five measured curves and the phase shifts included in the Python package."""
    model = ROOT / "examples/models/nicu"
    for suffix in ("inp", "bul", "ctr"):
        assert (model / f"Ni111_Cu.{suffix}").is_file()
    curves = re.findall(r"^ef=([^:]+):", (model / "Ni111_Cu.ctr").read_text(), re.MULTILINE)
    assert len(curves) == 5 and all((model / name).is_file() for name in curves)
    phase = ROOT / "data/phase"
    origins = (phase / "ORIGINS.txt").read_text()
    for name in ("Cu_BVH.phs", "Ni_BVH.phs"):
        assert (phase / name).is_file() and f"{name} |" in origins


def test_scripts():
    """Check both shell scripts without installing anything."""
    for path in (BINDER / "postBuild", BINDER / "start"):
        assert os.access(path, os.X_OK), path
        subprocess.run(["sh", "-n", path], check=True)
    # The CMake which pip downloads did not start in the image of Binder.
    assert (BINDER / "apt.txt").read_text().split() == ["cmake", "ninja-build"]
    build = (BINDER / "postBuild").read_text().splitlines()
    assert "CMAKE_BUILD_PARALLEL_LEVEL=2 python -m pip install --no-deps ." in build
    assert "python -c 'import matplotlib.pyplot'" in build
    probe = "import os; print(os.environ['PYTHON_CPU_COUNT'])"
    assert subprocess.check_output([BINDER / "start", sys.executable, "-c", probe], text=True).strip() == "1"


def test_links():
    """Check the badge and the buttons in notebook order, including the path in JupyterLab."""
    readme = (ROOT / "Readme.md").read_text(encoding="utf-8")
    page = (ROOT / "doc/notebooks.rst").read_text(encoding="utf-8")
    assert NOTEBOOKS and all(path.is_file() for path in NOTEBOOKS)
    targets = [LAUNCH + quote(path.relative_to(ROOT).as_posix(), safe="") for path in NOTEBOOKS]
    assert re.findall(r"\[!\[[^\]]+\]\(" + re.escape(BADGE) + r"\)\]\((\S+)\)", readme) == targets[:1]
    button = r"^\.\. image:: " + re.escape(BADGE) + r"\n   :alt: .+\n   :target: (\S+)$"
    assert re.findall(button, page, re.MULTILINE) == targets


if __name__ == "__main__":
    test_environment()
    test_inputs()
    test_scripts()
    test_links()
    print("Checked Binder for", ", ".join(path.name for path in NOTEBOOKS))
