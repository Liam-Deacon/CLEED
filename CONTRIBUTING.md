# Contributing

## Build prerequisites

CLEED builds “headless” (CLI tools + libraries) by default. GUI frontends are optional and require Qt.

### macOS (Homebrew)

```bash
brew install cmake ninja libtiff qt
```

Qt is keg-only on some setups; if `cmake` can’t find it, pass:

```bash
cmake -S . -B build -DWITH_QT=ON -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
```

### Debian/Ubuntu (apt)

Headless build deps:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config libtiff-dev
```

Qt6 GUI deps:

```bash
sudo apt-get install -y qt6-base-dev qt6-svg-dev
```

### Windows (winget + vcpkg)

Toolchain:

```powershell
winget install -e --id Microsoft.VisualStudio.2022.Community
winget install -e --id Kitware.CMake
winget install -e --id Ninja-build.Ninja
winget install -e --id Git.Git
winget install -e --id Python.Python.3.11
```

System libraries (matches CI approach) via vcpkg:

```powershell
git clone https://github.com/microsoft/vcpkg
.\vcpkg\bootstrap-vcpkg.bat
.\vcpkg\vcpkg.exe install tiff:x64-windows
```

Qt6: install via the official Qt installer, then point CMake at it (example):

```powershell
cmake -S . -B build -DWITH_QT=ON -DCMAKE_PREFIX_PATH="C:\Qt\6.6.0\msvc2019_64"
```

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The programs write the commit of the source into their result files (line `#rv`). CMake asks git for
it. If you build a package from files without git, set it: `-DCLEED_REVISION="0.1.0 2026-12-24"`.
Do not use the date of the build, because the same source must give the same programs.

## Python package

`python -m pip install .` compiles the programs and puts them into the package `cleed`
(scikit-build-core, see `pyproject.toml`). The version is only in the file `VERSION`. Each release needs a
new one: `pip install --upgrade` keeps an installed package with the same version.

Make the packages for PyPI from the output of `git archive`. It writes the commit into the file
`REVISION`, otherwise the programs write "unknown" into their result files:

```bash
mkdir source && git archive HEAD | tar -x -C source
python -m build --outdir dist source
python tools/check_wheel.py content dist/*
```

The workflow [Wheels](.github/workflows/wheels.yaml) does this for Linux, macOS and Windows. It
compares the results of the installed package with a normal build, runs the tests of the package, and
keeps the files as artifacts. Its upload to PyPI is off; the comment above the job `publish` says
what it needs.

A new phase shift file is only in the package if it is in the table of
[data/phase/ORIGINS.txt](data/phase/ORIGINS.txt), with its origin, and in the list `sdist.include`.

## What is published, and who agrees

Nothing becomes public only because of a tag. `python/tests/test_workflows.py` checks this.

| Step | What becomes public | Who agrees |
| ---- | ------------------- | ---------- |
| Merge into `master` | The web page of the documentation. The text of the next release is updated too, but it is a draft, which only maintainers see | The person who merges |
| A tag `v*` | Nothing. The wheels are built and tested | Nobody has to |
| Actions, Release | Nothing. The packages are built and tested, and are files of the run | Nobody has to |
| "Publish release" on the page of a draft | The release and its tag. For Homebrew the formula, as soon as its repository and token exist, but not for a pre-release | The maintainer who presses the button |
| Actions, Docker, with a tag | The image on `ghcr.io`. It gets the name `latest` only if this is chosen, and never for a pre-release | The person who starts it |
| Actions, Wheels, with `publish`, for a tag | The Python package on PyPI, only if the variable `PYPI_UPLOAD` is `on` | The person who starts it, and the reviewer of the environment `pypi`, as soon as the settings of the repository name one |

## Corrections which change results

People use old results in their work, and they must be able to find out if a result is wrong. If your
change can alter a result, or if a fault gave a wrong result without a message, add an entry to
[doc/corrections.rst](doc/corrections.rst) in the same pull request. The entry says:

1. which program and which input is concerned (keywords, options, values)
2. what was wrong, and how large the effect is, with a number from a named example
3. since when the fault exists (`git log -S`, `git blame`), and whether a release has it
4. how to recognise it in the files, and what to calculate again

Add a line to the table "Am I concerned?" and to the table of the commits if it is important. This
also applies if you find a fault but do not correct it: add it to "Known faults which are not
corrected". Crashes and refused input need only one line in the table of these faults.

## Pre-commit hooks (required before a pull request)

This repository uses `pre-commit` for lightweight, fast checks on changed files.

Install and enable the git hook:

```bash
python3 -m pip install pre-commit
pre-commit install
```

Run the hooks manually:

```bash
pre-commit run --all-files
```
