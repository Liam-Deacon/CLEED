# Guidance for coding agents and contributors

CLEED calculates the intensities of low energy electron diffraction (LEED) and fits surface structures to measured
curves. Researchers publish its numbers, so a wrong result without a message is the worst fault which a change can make.

[CONTRIBUTING.md](CONTRIBUTING.md) has the installation of the tools, the packages and the steps of a release.

## Read the file for your folder first

Some programs load only this file at the start. Open the other one yourself before you change anything there.

| You work on | Read first |
| --- | --- |
| `src/`: the C programs and the library | [src/AGENTS.md](src/AGENTS.md) |
| `tests/`, or a C test fails | [tests/AGENTS.md](tests/AGENTS.md) |
| `python/`, `pyproject.toml`, Python files in `tools/` | [python/AGENTS.md](python/AGENTS.md) |
| `doc/`: pages, figures, notebooks, the page which calculates in the browser | [doc/AGENTS.md](doc/AGENTS.md) |
| Measured curves, phase shifts, other data (`examples/`, `data/`) | [Data](#data) below |
| `packaging/`, `.github/workflows/`, `VERSION` | [Publishing](#publishing) below |
| `examples/webassembly/`, builds with Emscripten | [doc/webassembly.rst](doc/webassembly.rst) |
| A finding of a linter or of Codacy | [docs/static-analysis.md](docs/static-analysis.md) |

`doc/` and `docs/` are different folders. `doc/` is the documentation for users, which becomes the public web page.
`docs/` has two notes for developers. One of them, `docs/codebase-review.md`, describes December 2025 and not today.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DWITH_QT=OFF -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

A good run says `100% tests passed`. Without `-DWITH_PHASESHIFTS=OFF`, CMake can download an old package while it
configures. `ctest --test-dir` needs CMake 3.20. Run the tests of the changed part while you work, and all tests before
a pull request.

**CMake changes tracked files.** It makes `ftsmooth.h`, `latt.h`, `leed_ver.h`, `leed_ver_sym.h`, `patt.h`, `rfac_ver.h`
and `search_ver.h` in `src/include` and `src/mkiv/mkiv_ver.h` new, with the present version. Do not commit a change which
only CMake made. Look at it with `git diff`, then restore that file by name with `git restore`. If you changed one of these
headers or its template yourself, undo only the lines of the version, because `git restore` removes your work too.

## Rules which always apply

1. **Record each correction which can change a result** in [doc/corrections.rst](doc/corrections.rst), in the same pull
   request. Say which input is concerned, how large the effect is, since when, and what to calculate again. Measure the
   size and look up "since when" in the history. Do not guess. A fault which you find but do not correct is recorded
   there too. Details: [CONTRIBUTING.md](CONTRIBUTING.md#corrections-which-change-results).
2. **Never relax a limit or replace a reference value to make a test pass.** Find the reason. A result which missed its
   limit stays recorded with its number.
3. **Never change numerical code to satisfy a tool.** The order of two additions can change the last digits.
4. **Only add code with a known origin and a licence which fits** GPL-3.0-or-later, and nothing from "Numerical
   Recipes". `python3 tools/check_nr_free.py`, started in the main folder, looks for typical names of this book in
   `src/`. It prints nothing if all is well.
5. **Keep `doc/CLEED_Manual.pdf`.** It is the original manual and the reference for the old programs.
6. Correct the cause and not the symptom. Keep a change small, on one topic, and easy to undo. Add a test for it.

### Data

- Origin and licence must be known and written down before a file is added. If they are not known, ask, and do not add it.
- Measured curves: read [LICENCES.rst](examples/measured/LICENCES.rst), [DATA_SETS.rst](examples/measured/DATA_SETS.rst)
  and [PROTOCOL.rst](examples/measured/PROTOCOL.rst) in `examples/measured/`. The rules in the protocol were written
  before the results. Never edit them or an older entry. Add a dated entry with the reason to its list of changes.
  `python/tests/test_measured.py` tests this folder, see [python/AGENTS.md](python/AGENTS.md).
- Phase shifts: [data/phase/ORIGINS.txt](data/phase/ORIGINS.txt) says what is known about each file, and which files the
  Python package gets. The list `sdist.include` in `pyproject.toml` must name the same files. The program `phsh` writes
  the name of the user and the time into the first line of a file. Remove them before you add it.
- `examples/`, `data/phase/` and `share/` are installed as whole folders. Put no notes for developers into them.

### Publishing

These steps need an explicit yes of the owner of the repository, each time: merge into `master` (it publishes the web
page), tag, release or its draft, upload of a package or image, start of a workflow by hand, new public data set.
[CONTRIBUTING.md](CONTRIBUTING.md#release) has the steps, and a table of what becomes public and who agrees.

Do not change these workflows without the same yes: `release.yaml`, `release-drafter.yaml`, `wheels.yaml`,
`docker-publish.yaml`, `homebrew-update.yaml`, and the job `deploy` in `docs-pages.yaml`.
`python/tests/test_workflows.py` checks that a tag alone publishes nothing. After a change of the installed files, run
`ctest --test-dir build -R '^install$'`.

## From the branch to the pull request

Work in a worktree of your own, one for each topic, with a branch such as `fix/...`, `feat/...`, `docs/...`, `chore/...`:

```bash
git fetch origin
git worktree add -b <type>/<short-name> ../cleed-wt/<short-name> origin/master
```

Commit with the identity which the owner of the repository expects. Check `git config user.name` and `user.email` before
the first commit, because each commit keeps them, and `gh auth status` before you use `gh`. Subjects follow Conventional Commits, for example
`fix(latt): refuse a line without numbers`. The text says what changed, why, how it was tested, and what is still open.
Do not commit output of a build. If `git status` shows a new file of a build, add it to `.gitignore`.

Before each push, and so before the pull request:

```bash
python3 -m pre_commit run --all-files
ruff check .
bandit -c bandit.yml -q -r python tools doc examples src/scripts
```

`pre-commit` does not run ruff, bandit, eslint or the check of Markdown, but the job "quality" on GitHub does, and each
finding there is an error. The step "Install the tools" in `.github/workflows/quality.yaml` has the versions.

The description of the pull request follows
[.github/pull_request_template.md](.github/pull_request_template.md): the problem, the solution, whether a result can
change, the tests with commands and systems, links to issues and permalinks to the code, and what is left to do. Give a
text of several lines to `gh` with `--body-file`, because the shell can damage it in `--body`. A change which users
notice gets a line with the number of its pull request in `ChangeLog.txt`, under the version which is not released yet.

An issue needs the system and versions, the steps, the expected and the real result, and the messages. Split large work
into pull requests: tests which hold the present behaviour, then the change, then packages.
