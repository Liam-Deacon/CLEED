# Static analysis

Two services look for faults without running the programs: the job **quality** on GitHub, which is a condition for a
merge, and Codacy, which gives a grade.

## The job "quality"

`.github/workflows/quality.yaml` runs these tools with fixed versions. Every finding is an error. All commands also work
on your computer. The first two need a build with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` and
`python tools/list_sources.py build`. On macOS clang-tidy also needs
`--extra-arg=-isysroot$(xcrun --show-sdk-path)`.

| Tool | Files | Exceptions, each with a reason |
| --- | --- | --- |
| clang-tidy (`bugprone`, `cert`) | C and C++ files of the build | `.clang-tidy` |
| cppcheck | C and C++ files of the build, with the tests | `tools/cppcheck.txt` |
| ruff | Python | `pyproject.toml` |
| bandit (security) | Python | `bandit.yml` |
| eslint with the security rules | JavaScript | `eslint.config.mjs` |
| markdownlint | Markdown | `.markdownlint.yml` |
| shellcheck | shell scripts | in the script |
| actionlint | workflows | none |

The programs also have tests which make each allocation of memory fail once (`no_memory` in `tests/CMakeLists.txt`). The
job "sanitizers" runs all tests with the checks of the compiler for memory errors and undefined behaviour.

A rule is only switched off if it is wrong for this code, and the reason is written beside it. One place in a file is
better than a whole rule: `/* cppcheck-suppress <rule> ; <reason> */`, `// NOLINT(<rule>): <reason>`, `# noqa: <rule>`,
`# nosec <rule>`.

**Never change numerical code to satisfy a tool.** The order of two additions can change the last digits of a result. All
results must stay equal, bit for bit. A repair which changes a result needs an entry in `doc/corrections.rst`.

## Codacy

`.codacy.yml` lists what Codacy does not analyse: the output of builds, code of other authors, generated files, files
which no build uses, and the tests. Code of CLEED which is built must stay in the analysis.

Codacy analyses each file alone and does not know the compiler options. Some of its findings are wrong for this reason:

- **"struct member is never used"** (730 findings on 28th December 2026). A header describes a structure, and the source
  files use it. Three examples:
  - `leed_layer_t.rel_area` (`src/include/leed_def.h`) is set in `src/leed_nsym/linpovllayer.c`,
  - `crargs.r_type` (`src/include/crfac_def.h`) selects the R factor in `src/rfac/crfac.c`,
  - `pattern_t.n_domains` (`src/include/pattern.h`) is the end of a loop in `src/patt/patt_draw.c`.

  cppcheck reports no such member if it gets the whole project, as in the job "quality". All members were also searched
  by name in the source files: 36 were really unused, and they are removed. The headers therefore begin with
  `cppcheck-suppress-file unusedStructMember`. Do not write this into a source file.
- **"does not handle strings that are not \0-terminated"** for each `strlen`. All these strings come from `fgets`,
  `snprintf` or the command line. These functions always write the end of the string.

Codacy also reports functions with more than 50 lines or a cyclomatic complexity above 8. Most of them are the numerical
part of the LEED programs. They stay as they are, because to divide them has a risk for the results and no advantage for
the user. New functions should be shorter.
