# Tests of the C programs

They run with `ctest` and are defined in `tests/CMakeLists.txt`. The tests of the Python package are in `python/tests`,
see [python/AGENTS.md](../python/AGENTS.md). The commands for the build are in the [main AGENTS.md](../AGENTS.md).

## Which tests belong to what

| Changed | Run in the main folder after the build |
| --- | --- |
| `src/leed_nsym`, `src/leed_sym` | `ctest --test-dir build -R '^leed\.'` |
| `src/rfac` | `ctest --test-dir build -R 'rfac'` |
| `src/search` | `ctest --test-dir build -R 'search'` |
| `src/cleed_core` | `ctest --test-dir build -R '^core\.'` |
| `doc/start_here.rst`, `doc/library.rst`, `doc/manual` | `ctest --test-dir build -R '^doc\.'` |

`ctest --test-dir build -N` lists all names. At the end run all of them, because `args.*`, `no_memory.*` and `install`
test every program.

## If a test fails

1. Does it also fail without your change? Build the commit from which you started and look.
2. If not, your change is the reason. Correct the change. Do not raise the limit, and do not make a reference new.
   If the old value was wrong, show this in another way, and write the entry for `doc/corrections.rst`.
3. These fail because of the computer:
   - `leed.mixed_sites` in a build folder with a long path. The test writes full paths into an input file, and a line
     may have 255 characters. Use a shorter folder.
   - `cleed.mode` if `/tmp` cannot be written.

Some tests exist only with their program or system: `gui.*` needs Qt 6 and `-DWITH_QT=ON`, `mkiv.*` needs libtiff,
`no_memory.*` needs GCC or Clang.

## What the tests do not see

`leed.example_*` compares `cleed_sym` with `cleed_nsym`. A fault in code which both use passes. So also compare the
results from before and after your change, see "Results" in [src/AGENTS.md](../src/AGENTS.md).

## Reference values

- `tests/data/nicu.res` is not used by `ctest`. The packages of all systems are compared with it
  (`packaging/check.sh`). It only changes together with an entry in `doc/corrections.rst`.
- `patt_reference.h` is made by `patt_reference.py`, which calculates in another way than the program. Do not edit it.
- The numbers in `doc/start_here.rst` and in the chapters of `doc/manual` are references too.

## New tests

- Write the test first and see it fail with the old code. At the end break your code on purpose and see it fail again.
- A test gives the same answer each time. Fix the seed of random numbers.
- Compare with a formula, another method or a published value, not only with the present output of the program. Write
  beside a limit where it comes from.
- Tests of `csearch` use the small programs in `tests/fakes` in place of the LEED calculation, so that they are fast.
- A test which looks for NaN needs `-fno-fast-math`. On Windows, link the library with `Static` in its name. Copy both
  from a test nearby.
