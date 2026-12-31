# The Python package

The package `cleed` starts the C programs, reads and writes their files, and loads the library `cleed_core`. The rules
in the [main AGENTS.md](../AGENTS.md) apply here too. A change of a fit, an R factor or an error bar is a change of a
result.

## Test

Build the C programs first (main AGENTS.md), then in the main folder:

```bash
CLEED_BIN="$PWD/build/src" PYTHONPATH=python python3 -m pytest python/tests/test_errors.py
CLEED_BIN="$PWD/build/src" PYTHONPATH=python python3 -m pytest
```

**Always set `CLEED_BIN`.** Without it the package uses its own programs, or those of any CLEED in `PATH`, and you test
another version. The tests remove all other variables of CLEED. Tests which need ASE, matplotlib or PySide6 are skipped
if these are missing, so read the number of skipped tests. The window has its own workflow, `window.yaml`, because all
others skip `python/tests/ui`.

Some tests run code and compare numbers of pages: `python_package.rst`, `symmetry.rst`, `search_methods.rst`,
`start_spread.rst` and `held_out_beams.rst` in `doc/`. Change the page and the code together.

## Code

- Python 3.9 is the oldest version. Newer syntax for types needs `from __future__ import annotations`. Only the window
  needs Python 3.10.
- NumPy is the only package which is always there. Import ASE and matplotlib inside of the function which needs them,
  and PySide6 only in `python/cleed/ui`. The pull request must give the reason for a new dependency.
- Lines have up to 120 characters. Do not format old files anew.
- Every public function has a docstring with units (angstrom, eV, degrees). Pages in `doc/` show these texts, most of
  them `python_package.rst`, so a new public name needs a line there.
- `bandit` and `ruff` must find nothing. An exception stands in its line with the rule and the reason:
  `# nosec B102: the example on our own page`.
- If a program fails or warns, pass this on as `CleedError` or `CleedWarning`. Do not return a number which looks good.

## What gets into the package

- Everything in `python/cleed` can get into the wheel. Put notes, data for tests and guidance somewhere else.
- The source archive has only the files which `sdist.include` in `pyproject.toml` names. A new folder, or a file which
  does not end with `.py`, needs a line there. Otherwise it works in the checkout and is missing after `pip install`.
- `python3 tools/check_wheel.py content <files>` lists and checks finished packages.
- Never upload a package. See "Publishing" in the main AGENTS.md.
