# The C programs and the library

The rules in the [main AGENTS.md](../AGENTS.md) apply here too, above all those about results and about the origin of
code. [tests/AGENTS.md](../tests/AGENTS.md) says which tests belong to which folder.

## Before you edit a file

- **Not every C file is built.** `.codacy.yml` lists them under "C files which are in no CMakeLists.txt", for example
  `leed_nsym/lmscompl.c` (the one in `leed_sym/` is used) and all `search/*_gsl.c`. A change there has no effect.
- **Some headers are made from a template.** Correct `latt.h.in` and the others which end with `.h.in`, and the tracked
  header beside it in the same way. A change only in the header is lost when CMake configures. CMake also writes the
  version into it. Undo only what you did not change before you commit, because `git restore` would remove your work too.
- `linpdebtemp.c` exists in `leed_nsym/` and in `search/`, and both are used. Correct both.
- `cleed_nsym`, `cleed_sym` and `cleed` use the same library `leed`, with files of `leed_nsym/` and `leed_sym/`. A change
  there can concern all three, and each search, which starts them.
- `cleed_core.h` and `cleed_core.hpp` in `include/` are the interface for other projects, see
  [doc/library.rst](../doc/library.rst) before you change them. The other headers there are installed too, but they may
  change.
- `contrib/` is the work of other authors. Do not change it.
- Only CMake is built and tested. The files `Makefile.am` and `Makefile.gcc` are old.

## Results

On one computer with one compiler, a change which is not meant to alter results must print the same numbers as before.
Build the commit from which you started in a second worktree, with the same options, make `old.res` there and copy it to
the main folder of this one. Never take a result file which you found. Then compare without any tolerance:

```bash
# in the worktree of the start commit with "-o old.res", here with "-o new.res"
CLEED_PHASE=data/phase build/src/leed_nsym/cleed_nsym -i examples/models/nicu/Ni111_Cu.inp \
  -b examples/models/nicu/Ni111_Cu.bul -o new.res > /dev/null
python3 tools/compare_results.py old.res new.res --limit 0
```

`0.0e+00` means that all printed numbers of this example are equal, with their seven digits. Without
`--limit`, the tool allows the rounding of different systems. Its first lines say where this limit comes from. Do not make
it larger. Use an example which reaches your code: `nicu` is small, with three atoms
in its `.inp` file, and `examples/models/nio` has nine. Compare `cleed_sym` too if the file is shared.

A Release build uses `-ffast-math`. The compiler may then remove tests for NaN and infinity. `search/CMakeLists.txt`
shows how a file gets `-fno-finite-math-only`.

## Code

- This folder is searched for typical names of a textbook whose code must not be used, see
  `tools/check_nr_free.py`. The search includes comments and Markdown files, this one too. Do not write the name of the
  book here. If you replace an algorithm, name the article from which you made your own code.
- Check every allocation, and stop with a message if it fails. The tests `no_memory.*` make each one fail once.
- Input which is wrong or not used gets a message which names the line. It is never ignored in silence.
- Keep the style of the file. Do not format old files anew.

After a change of memory or indices, run the tests with the checks of the compiler, as the job "sanitizers" does. They
are much slower than the normal ones, so begin with the group of your folder (`-R`, see tests/AGENTS.md):

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Release -DWITH_QT=OFF -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF \
  -DCMAKE_C_FLAGS="-g -fsanitize=address,undefined -fno-sanitize-recover=all" \
  -DCMAKE_CXX_FLAGS="-g -fsanitize=address,undefined -fno-sanitize-recover=all"
cmake --build build-asan --parallel
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-asan --output-on-failure
```
