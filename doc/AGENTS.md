# The documentation for users

This folder is the Sphinx documentation. A merge into `master` publishes it as the web page. Notes for developers belong
into `docs/`, which is another folder. The rules in the [main AGENTS.md](../AGENTS.md) apply here too.

## Do not remove or edit

- `doc/CLEED_Manual.pdf` is the original manual of CLEED by Georg Held, and the reference for the old programs, their
  files and algorithms. Keep it in git. If it has to move, correct all links to it.
- `doc/manual/` is the text of this manual as pages, corrected against the programs. If a chapter contradicts the pages
  about programs and file formats, the pages are right.
- Output of a build: `doc/_build`, `doc/generated_notebooks`, `doc/generated_static`, `doc/web_programs`. Sphinx copies
  the notebooks from `examples/notebooks` and two scripts from `examples/webassembly`. Change them there.

## Numbers and figures are results

- Never correct a number, an output or a curve by hand. Calculate it again with the script which made it. Most of these
  scripts are in `doc/tools`, and their first lines say what they need. If the number changed because of the programs, it
  needs an entry in `doc/corrections.rst`.
- Tests read some pages. After a change of `start_here.rst`, `library.rst` or `doc/manual`, run
  `ctest --test-dir build -R '^doc\.'`. For pages about the Python package see [python/AGENTS.md](../python/AGENTS.md).
- Notebooks keep their output in the file. This compares it with a new run of your build, as GitHub does. It needs
  `matplotlib nbclient ipykernel ipywidgets`:
  `CLEED_BIN="$PWD/build/src" CLEED_PHASE="$PWD/data/phase" PYTHONPATH=python python3 doc/tools/run_notebooks.py --check`
- The three drawings `ni111_*.svg` come from a script, see
  [skills/structure-figures/SKILL.md](../skills/structure-figures/SKILL.md).

## Write

- Pages are reStructuredText. Indentation and blank lines have a meaning, tabs are not allowed. If you do not write it
  often, read [skills/restructured-text/SKILL.md](../skills/restructured-text/SKILL.md).
- A new page needs a place in a `toctree`. Use `toctree` and not `include`, so that links to the page work.
- Do not put other Markdown files into this folder. `conf.py` leaves out only `AGENTS.md`, `CLAUDE.md` and
  files named `README.md`.
- Use plain English and short sentences. Say what was measured or calculated, with which example, and what is not known.
  Do not write that a method is proven because two programs agree.
- A source needs an entry in `references.bib`, and you must have read it. Say so if you only read the abstract.

## Build and check

```bash
python3 -m pip install -r doc/requirements.txt
(cd doc && mkdir -p _build/doxygen && doxygen doxyfile.conf)
make -C doc html SPHINXOPTS="--keep-going -n -W -j auto"
```

A good build ends with `Build finished. The HTML pages are in _build/html.` Every warning is an error, as on GitHub.
The pages about the library need Doxygen.

The scripts of the web pages are in `doc/_static/try_it`, `doc/_static/interactive` and `examples/webassembly`. eslint
checks them, and the first lines of `eslint.config.mjs` have the commands. `doc/tools/test_interactive.py` and
`doc/tools/test_try_it.py` test the pages in a browser. The second one needs the programs from
`doc/tools/build_web_programs.sh`, see [webassembly.rst](webassembly.rst).
