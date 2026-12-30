#!/usr/bin/env python3
"""Check the packages for PyPI before they are published.

content <file> ...                  list a wheel or a source archive (*.tar.gz), and check what is in it
results <source> <normal build>     compare the installed package with the programs of a normal build with CMake (its
                                    folder "build", or where it is installed): the examples of the documentation must
                                    give the same files, byte for byte, except for dates and computing times

Windows needs the package pefile for "content", Linux the program readelf.
"""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import sysconfig
import tarfile
import tempfile
import zipfile
from pathlib import Path

PROGRAMS = ("caoi_leed", "caoi_rfac", "cleed", "cleed_nsym", "cleed_sym", "crfac", "csearch", "debye", "ftsmooth", "latt",
            "patt")

# parts of the operating system, and vcruntime140.dll, which is beside python.exe (see environment_for in
# python/cleed/programs.py). Everything else would be missing on another computer, also msvcp140.dll for C++.
SYSTEM_LIBRARIES = re.compile(
    r"/usr/lib/libSystem\.B\.dylib"
    r"|lib(c|m|pthread)\.so\.\d|ld-linux.*\.so\.\d|libc\.musl-.*\.so\.1"
    r"|(kernel32|user32|advapi32|ws2_32|psapi|api-ms-win-crt-.*|vcruntime140(_1)?)\.dll", re.IGNORECASE)

# folders of the computer which has compiled the programs, and home folders in the source code
NAMES = rb"""[/\\]+[^\x00-\x1f"'`<>$%*{}|]{3,}"""
FOLDERS = re.compile(rb"(/(Users|home|private|root|tmp|project)|(?i:[A-Z]:\\+(a|Users)))" + NAMES)
HOME_FOLDERS = re.compile(rb"(/(Users|home)|(?i:[A-Z]:\\+Users))" + NAMES)

# asctime() of C, for example "Sun Dec 27 18:48:25 2026"
DATE = re.compile(rb"\b(Mon|Tue|Wed|Thu|Fri|Sat|Sun) [A-Z][a-z]{2} [ \d]\d \d\d:\d\d:\d\d \d{4}\b")


def libraries(path: Path) -> list[str]:
    """The shared libraries which a program needs."""
    start = path.read_bytes()[:4]
    if start[:2] == b"MZ":
        import pefile

        with pefile.PE(path) as program:  # Windows cannot delete an open file
            return [entry.dll.decode() for entry in getattr(program, "DIRECTORY_ENTRY_IMPORT", [])]
    if start == b"\x7fELF":
        text = subprocess.run(["readelf", "-d", path], check=True, capture_output=True, text=True).stdout
        return re.findall(r"\(NEEDED\).*\[(.*)\]", text)
    text = subprocess.run(["otool", "-L", path], check=True, capture_output=True, text=True).stdout
    return [name for name in re.findall(r"^\t(\S+)", text, re.M) if not name.endswith("/" + path.name)
            and not name.startswith("@rpath/libcleed_core.")]  # its own name


def phase_shifts(text: str) -> set[str]:
    return set(re.findall(r"^(\S+\.phs) +\|", text, re.M))


def files_of(wheel: zipfile.ZipFile) -> list[zipfile.ZipInfo]:
    return [info for info in wheel.infolist() if not info.is_dir()]  # delocate also writes the folders


def check_ui(names: set[str], prefix: str) -> list[str]:
    """Check the optional window in the wheel or source archive, including its simulated data."""
    folder = prefix + "cleed/ui/"
    expected = {"__init__.py", "plot.py", "run.py", "window.py", "example/README.txt",
                "example/demo.inp", "example/demo.bul", "example/demo.res"}
    actual = {name[len(folder):] for name in names if name.startswith(folder)}
    faults = [f"unexpected or missing UI file: {name}" for name in sorted(actual ^ expected)]
    for notice in ("COPYING.LESSER", "QT-NOTICES.txt"):
        if not any(Path(name).name == notice for name in names):
            faults.append(f"missing {notice}")
    faults += [f"unexpected file {name}" for name in names if any(part in name for part in
               ("src/cleed-gui/", "src/mkiv-gui/", "PySide6/", "shiboken6/", "__pycache__/"))]
    return faults


def check_wheel(path: Path) -> list[str]:
    faults = []
    with zipfile.ZipFile(path) as wheel, tempfile.TemporaryDirectory() as folder:
        for info in files_of(wheel):
            name, data, note = info.filename, wheel.read(info), ""
            if re.match(r"cleed/_programs/(bin|lib)/", name):
                program = Path(folder, Path(name).name)
                program.write_bytes(data)
                needed = libraries(program)
                note = "needs " + ", ".join(needed)
                faults += [f"{name} needs {library}" for library in needed if not SYSTEM_LIBRARIES.fullmatch(library)]
                if re.fullmatch(r"cleed/_programs/bin/\w+", name) and not info.external_attr >> 16 & 0o100:
                    faults.append(f"{name} cannot be executed")
            faults += [f"{name} has the folder {found[0].decode('latin-1')}" for found in FOLDERS.finditer(data)]
            print(f"{info.file_size:9} {name}  {note}")
        names = {info.filename for info in files_of(wheel)}
        faults += check_ui(names, "")
        entries = [wheel.read(name) for name in names if name.endswith(".dist-info/entry_points.txt")]
        if not any(re.search(rb"(?m)^cleed-gui\s*=\s*cleed\.ui:main\s*$", data) for data in entries):
            faults.append("missing cleed-gui launcher")
        programs = {re.sub(r"\.exe$", "", name[len("cleed/_programs/bin/"):]) for name in names
                    if name.startswith("cleed/_programs/bin/") and not name.endswith(".dll")}
        if programs != set(PROGRAMS):
            faults.append(f"other programs than expected: {sorted(programs ^ set(PROGRAMS))}")
        core = {name for name in names if re.search(r"/(lib)?cleed_core\.(dylib|so|dll)$", name)}
        if len(core) != 1 or len([name for name in names if re.search(r"\.(dylib|so|dll|a|lib)\b", name)]) != 1:
            faults.append("the only library must be cleed_core")
        files = {Path(name).name for name in names if name.endswith(".phs")}
        if files != phase_shifts(wheel.read("cleed/_programs/phase/ORIGINS.txt").decode()):
            faults.append("the phase shifts are not those of ORIGINS.txt")
        if not any(name.endswith("/COPYING") for name in names):
            faults.append("the text of the GPL is missing")
        size = sum(info.file_size for info in files_of(wheel))
    print(f"{size:9} {path.name}: {len(names)} files, {path.stat().st_size} bytes as a wheel")
    return faults


def check_archive(path: Path) -> list[str]:
    faults, files = [], {}
    with tarfile.open(path) as archive:
        for member in archive:
            if member.isfile():
                files[member.name.partition("/")[2]] = archive.extractfile(member).read()
    faults += check_ui(set(files), "python/")
    for folder in sorted({"/".join(name.split("/")[:2]) for name in files}):
        inside = [data for name, data in files.items() if name == folder or name.startswith(folder + "/")]
        print(f"{sum(map(len, inside)):9} {folder}  {len(inside)} files")
    print(f"{sum(map(len, files.values())):9} {path.name}: {len(files)} files, {path.stat().st_size} bytes as an archive")
    faults += [f"{name} has the folder {found[0].decode('latin-1')}" for name, data in files.items()
               for found in HOME_FOLDERS.finditer(data)]
    if {Path(name).name for name in files if name.startswith("data/")} - {"ORIGINS.txt"} != phase_shifts(
            files["data/phase/ORIGINS.txt"].decode()):
        faults.append("the phase shifts are not those of ORIGINS.txt")
    if not re.match(rb"[0-9a-f]{40} ", files["REVISION"]):
        faults.append("REVISION has no commit: make the source archive from the output of git archive")
    return faults


def content(files: list[str]) -> list[str]:
    faults = []
    for path in map(Path, files):
        faults += check_wheel(path) if path.suffix == ".whl" else check_archive(path)
    return faults


#: folder in examples, and commands. The output of command 1 goes to 01.out and 01.err.
EXAMPLES = [
    ("models/nicu", [
        "cleed_nsym -i Ni111_Cu.inp -b Ni111_Cu.bul -o nicu.res",
        "crfac -c Ni111_Cu.ctr -t nicu.res",
        "crfac -c Ni111_Cu.ctr -t nicu.res -r r2 -s -8,0,0.25 -v 4.5",
        "crfac -c Ni111_Cu.ctr -t nicu.res -a all -o nicu.rf",
        "crfac -w iv -c Ni111_Cu.ctr -t nicu.res",
        "cleed -i Ni111_Cu.inp -b Ni111_Cu.bul -o part1.res -p 1/2",
        "cleed_nsym -e -i Ni111_Cu.inp -b Ni111_Cu.bul -o check.res",
        "cleed_sym -i Ni111_Cu.inp -b Ni111_Cu.bul -o a.res -w bulk.mat",
        "cleed_sym -i Ni111_Cu.inp -b Ni111_Cu.bul -o b.res -r bulk.mat",
        "csearch -i Ni111_Cu.inp -d 0.05 --max-evals 10",
        "csearch -i Ni111_Cu.inp -s de --de-pop 5 --max-iters 2 -d 0.2 --seed 7",
        "ftsmooth -i nicu_10.fsm -o nicu_10.smo -m s",
        "ftsmooth -i nicu_10.fsm -o nicu_10.sm2 -m s -c 0.2 -t 5 -y -r 100:300",
        "debye -D 450 -M 58.7 -T 300",
        "latt -t fcc -a 3.52 -n Ni -h 1 -k 1 -l 1 --max-layers 3 --max-cells 2 -o ni111.xyz",
        "latt -t hcp -a 2.507 -c 4.069 -n Co -o co0001.xyz",
        "latt -i Ni111_Cu.bul -o ni.xyz",
        "caoi_leed -i Ni111_Cu.inp -b angles.bul -o anglesx.res",
        "caoi_rfac -c angles.ctr -t anglesx.res",
    ]),
    ("models/nio", [
        "cleed_nsym -i Ni111_2x2O.inp -b short.bul -o nio.res",
        "cleed_sym -i Ni111_2x2O.inp -b short.bul -o sym.res",
    ]),
    ("patt", ["patt -i fcc111.r3.patt -o r3.ps", "patt -i fcc111.r3.patt -o r3.svg"]),
]


def prepare(folder: Path) -> None:
    """Input for two angles as in the documentation of caoi_leed, and a calculation with few energies."""
    if (folder / "Ni111_Cu.bul").exists():
        text = re.sub(r"(?m)^(it|ip|sr):.*\n", "", (folder / "Ni111_Cu.bul").read_text("latin-1"))
        (folder / "angles.bul").write_text(text + "sa: 2\nipt: 1  0. 0.\nipt: 2 90. 5.\n", "latin-1")
        (folder / "angles.ctr").write_text("ia: 1 ef=nicu_10.fsm:ti=(1.00,0.00)\nia: 1 ef=nicu_01.fsm:ti=(0.00,1.00)\n"
                                           "ia: 2 ef=nicu_10.fsm:ti=(1.00,0.00)\n")
    if (folder / "Ni111_2x2O.bul").exists():
        text = (folder / "Ni111_2x2O.bul").read_text("latin-1")
        (folder / "short.bul").write_text(re.sub(r"(?m)^ef:.*", "ef: 90", text), "latin-1")


def run_examples(source: Path, target: Path, find, extra: dict[str, str]) -> tuple[dict[str, bytes], int]:
    """The files after all commands, and how many of them the programs have written."""
    names = ("CLEED_", "CSEARCH_", "CAOI_")
    environment = {name: value for name, value in os.environ.items() if not name.startswith(names)}
    environment.update(extra, CLEED_PHASE=str(source / "data" / "phase"))
    inputs = {}
    for example, commands in EXAMPLES:
        folder = target / example
        shutil.copytree(source / "examples" / example, folder)
        prepare(folder)
        inputs.update({path: path.read_bytes() for path in folder.rglob("*") if path.is_file()})
        for number, command in enumerate(commands, 1):
            program, *options = command.split()
            with open(folder / f"{number:02d}.out", "wb") as output, open(folder / f"{number:02d}.err", "wb") as errors:
                code = subprocess.run([find(program), *options], cwd=folder, env=environment, stdout=output,
                                      stderr=errors).returncode
            if code:
                raise SystemExit(f"{command}: status {code}\n{(folder / f'{number:02d}.err').read_text('latin-1')}")
            if program == "csearch":  # the next search writes the same files
                for file in folder.glob("Ni111_Cu.[lprv]*"):
                    file.rename(file.with_name(f"{number:02d}_{file.name}"))
    files, written = {}, 0
    for path in sorted(target.rglob("*")):
        if path.is_file():
            written += path.read_bytes() != inputs.get(path)
            data = DATE.sub(b"<date>", path.read_bytes())
            data = re.sub(rb"(?m)(\(leed_cpu_time\).*?):.*$", rb"\1", data)
            files[path.relative_to(target).as_posix()] = data
    return files, written


def results(source: str, normal: str) -> list[str]:
    """The commands of this environment, and the programs of the normal build."""
    suffix = ".exe" if os.name == "nt" else ""

    def command(name: str) -> str:
        return shutil.which(name, path=sysconfig.get_path("scripts")) or sys.exit(f"{name}: the package is not installed")

    def program(name: str) -> str:
        found = [path for path in sorted(Path(normal).resolve().rglob(name + suffix)) if path.is_file()]
        return str(found[0]) if found else sys.exit(f"{name} is not in {normal}")

    single = {"CSEARCH_LEED": "cleed_nsym", "CSEARCH_RFAC": "crfac", "CAOI_LEED": "cleed_nsym", "CAOI_RFAC": "crfac"}
    with tempfile.TemporaryDirectory() as folder:
        root = Path(source).resolve()
        first, written = run_examples(root, Path(folder, "1"), command, {name: single[name] for name in ("CAOI_LEED", "CAOI_RFAC")})
        second, _ = run_examples(root, Path(folder, "2"), program, {name: program(value) for name, value in single.items()})
    names = sorted(first.keys() | second.keys())
    different = [f"{name} is different" for name in names if first.get(name) != second.get(name)]
    print(f"{sum(len(commands) for _, commands in EXAMPLES)} commands: "
          f"{len(names) - len(different)} of {len(names)} files are the same "
          f"({written} written by the programs, {len(names) - written} copies of the input)")
    return different


def main(arguments: list[str]) -> int:
    tasks = {"content": lambda *files: content(list(files)), "results": results}
    if len(arguments) < 2 or arguments[0] not in tasks:
        print(__doc__, file=sys.stderr)
        return 2
    faults = tasks[arguments[0]](*arguments[1:])
    for fault in faults:
        print("***", fault, file=sys.stderr)
    return 1 if faults else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
