"""Run the notebooks in examples/notebooks.

    python3 doc/tools/run_notebooks.py            run them and save the new output
    python3 doc/tools/run_notebooks.py --check    compare the printed text with the saved one

The programs of CLEED must be installed (or CLEED_BIN set), and the packages cleed,
matplotlib, nbclient, ipykernel and ipywidgets.
"""

import re
import sys
from pathlib import Path

import nbformat
from nbclient import NotebookClient

FOLDER = Path(__file__).resolve().parents[2] / "examples" / "notebooks"
NUMBER = re.compile(r"-?\d+(?:\.\d+)?")
VARIES = "varies"  # tag of cells with searches which can end somewhere else on another computer


def printed(cell):
    return "".join(o["text"] for o in cell.get("outputs", []) if o.get("name") == "stdout")


def close(old, new):
    """Whole numbers must be equal, others may differ by one unit of the last printed digit."""
    digits = len(old.partition(".")[2])
    return old == new or (digits > 0 and abs(float(old) - float(new)) < 1.01 * 10.0**-digits)


def same(old, new, varies=False):
    """Compare two printed texts: the same words, and numbers which are close."""
    return NUMBER.sub("#", old).split() == NUMBER.sub("#", new).split() and (
        varies or all(map(close, NUMBER.findall(old), NUMBER.findall(new)))
    )


def differences(before, after):
    """Messages for all cells which do not print the same."""
    old, new = ([printed(cell) for cell in notebook.cells] for notebook in (before, after))
    if not any(old):
        return ["no saved output"]
    tags = [cell.metadata.get("tags", []) for cell in before.cells]
    return [
        f"cell {number}, saved:\n{a}\nnow:\n{b}"
        for number, (a, b, tag) in enumerate(zip(old, new, tags))
        if not same(a, b, VARIES in tag)
    ]


def clean(notebook):
    """Remove what changes with each run, and widgets, which need Python behind the page.

    Join the printed lines of a cell.
    """
    notebook.metadata.pop("widgets", None)
    notebook.metadata["language_info"] = {"name": "python"}
    for cell in notebook.cells:
        cell.metadata.pop("execution", None)
        if "outputs" in cell:
            outputs = []
            for output in cell.outputs:
                if outputs and output.get("name") == outputs[-1].get("name") == "stdout":
                    outputs[-1]["text"] += output["text"]
                elif "application/vnd.jupyter.widget-view+json" not in output.get("data", {}):
                    outputs.append(output)
            cell.outputs = outputs


def main(check):
    problems = 0
    paths = sorted(FOLDER.glob("*.ipynb"))
    if not paths:
        sys.exit(f"no notebooks in {FOLDER}")
    for path in paths:
        saved, notebook = (nbformat.read(path, as_version=4) for _ in range(2))
        folder = {"metadata": {"path": str(FOLDER)}}
        NotebookClient(notebook, timeout=1800, kernel_name="python3", resources=folder).execute()
        outputs = [output for cell in notebook.cells for output in cell.get("outputs", [])]
        messages = [f"warning: {output['text']}" for output in outputs if output.get("name") == "stderr"]
        if check:
            messages += differences(saved, notebook)
        else:
            clean(notebook)
            nbformat.write(notebook, path)
        print(f"{path.name}: {'checked' if check else 'saved'}, {len(messages)} problems", *messages, sep="\n")
        problems += len(messages)
    return problems > 0


if __name__ == "__main__":
    raise SystemExit(main("--check" in sys.argv[1:]))
