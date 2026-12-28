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

## Packages for users of C and C++

[doc/library.rst](doc/library.rst) says how a project uses them. The files of each package are chosen in
[CMakeModules/CleedPackages.cmake](CMakeModules/CleedPackages.cmake). The recipes are
[conanfile.py](conanfile.py) for Conan and [packaging/vcpkg](packaging/vcpkg) for vcpkg (`vcpkg.json`
in the main folder is something else: the libraries which CLEED needs). To test them here:

```bash
conan create . --build=missing
VCPKG_ROOT=<folder of vcpkg> packaging/vcpkg/check.sh arm64-osx      # or x64-linux, x64-windows
packaging/check.sh <folder with an unpacked archive of a release>
```

The workflow [Packages](.github/workflows/packages.yaml) makes and tests all packages on all systems.
Its last job compares the results of cleed_nsym and cleed_sym from all systems with
[tools/compare_results.py](tools/compare_results.py). The numbers are not equal bit for bit, because
compilers and mathematical libraries round differently. The program says where its limit comes from. If
a system is above the limit, look for the reason and do not make the limit larger.

## Release

1. Write the new version into the files `VERSION` and `packaging/vcpkg/cleed/vcpkg.json`, for example
   `0.3.0` or `0.3.0-rc.1`. `python tools/check_version.py` compares them.
2. Actions, Release, Run workflow, with this version. It tests everything and makes a draft of the
   release with all packages and `SHA256SUMS`. Look at the draft and try the package for your system.
3. Publish the draft: with the button on its page, or run the workflow again with `publish`. GitHub makes
   the tag then.
4. Start Docker by hand, it asks for the tag. If you used the button, Wheels and Homebrew start by
   themselves. After `publish` start them by hand too. For Wheels choose the tag in the menu.
5. The upload to PyPI is a separate step, see the comment in
   [wheels.yaml](.github/workflows/wheels.yaml).

A release and its draft need the branch `master`. For the packages of another branch, run Packages. If
something was merged after step 2, run Release again: the packages and the tag belong to the commit of
that run. If there is a draft of the same version for another branch, the workflow stops and changes
nothing. The text of the release comes from the
pull requests. To change it, edit the draft, or start Release Drafter before step 2: later it does not
change a draft which has packages.

Homebrew needs a repository and a token which do not exist yet, see the comment in
[homebrew-update.yaml](.github/workflows/homebrew-update.yaml).

### What is published, and who agrees

Nothing becomes public only because of a tag. `python/tests/test_workflows.py` checks this.

| Step | What becomes public | Who agrees |
| ---- | ------------------- | ---------- |
| Merge into `master` | The web page of the documentation | The person who merges |
| A tag `v*` | Nothing. The wheels are built and tested | Nobody has to |
| Actions, Packages | Nothing. The packages are built and tested, and are files of the run | Nobody has to |
| Actions, Release Drafter | Nothing. It writes the text of the next release into a draft, which only maintainers see | The person who starts it, only for `master` |
| Actions, Release | Nothing. The packages are in the draft | The person who starts it, only for `master` |
| "Publish release" on the page of the draft, or Release with `publish` | The release, its packages and its tag. A pre-release never gets the mark "Latest" | The maintainer who presses the button. For `publish` the person who starts it, and the reviewer of the environment `release`, as soon as the settings of the repository name one |
| Actions, Homebrew, or by itself after the button | The formula, as soon as its repository and its token exist, but not for a pre-release | The maintainer who published the release |
| Actions, Docker, with a tag | The image on `ghcr.io`. It gets the name `latest` only if this is chosen, and never for a pre-release | The person who starts it |
| Actions, Wheels, with `publish`, for a tag | The Python package on PyPI, only if the variable `PYPI_UPLOAD` is `on` | The person who starts it, and the reviewer of the environment `pypi`, as soon as the settings name one |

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
