"""Run the notebooks in examples/notebooks.

    python3 doc/tools/run_notebooks.py            run them and save the new output
    python3 doc/tools/run_notebooks.py --check    compare the printed numbers with the saved ones

The programs of CLEED must be installed (or CLEED_BIN set), and the packages cleed,
matplotlib, nbclient, ipykernel and ipywidgets.
"""

import re
import sys
from pathlib import Path

import nbformat
from nbclient import NotebookClient

FOLDER = Path(__file__).resolve().parents[2] / "examples" / "notebooks"


def printed_numbers(notebook):
    """Numbers with a decimal point in the printed text, for each cell."""
    result = []
    for cell in notebook.cells:
        outputs = cell.get("outputs", [])
        text = "".join(o.get("text", "") for o in outputs if o.get("name") == "stdout")
        result.append([float(number) for number in re.findall(r"-?\d+\.\d+", text)])
    return result


def same(old, new):
    """Heights and R factors may differ by 0.01, numbers above 10 (percent) by 2 %."""
    return [len(cell) for cell in old] == [len(cell) for cell in new] and all(
        abs(a - b) <= (0.0101 if abs(a) < 10 else 0.02 * abs(a))
        for x, y in zip(old, new) for a, b in zip(x, y)
    )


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
    failed = False
    for path in sorted(FOLDER.glob("*.ipynb")):
        notebook = nbformat.read(path, as_version=4)
        before = printed_numbers(notebook)
        folder = {"metadata": {"path": str(FOLDER)}}
        NotebookClient(notebook, timeout=1800, kernel_name="python3", resources=folder).execute()
        outputs = [output for cell in notebook.cells for output in cell.get("outputs", [])]
        errors = [output["text"] for output in outputs if output.get("name") == "stderr"]
        if errors:
            print(f"{path.name}: warnings\n{''.join(errors)}")
            failed = True
        after = printed_numbers(notebook)
        if not check:
            clean(notebook)
            nbformat.write(notebook, path)
        elif not same(before, after):
            print(f"{path.name}: other numbers\n{before}\n{after}")
            failed = True
        print(f"{path.name}: {'checked' if check else 'saved'}")
    return failed


if __name__ == "__main__":
    raise SystemExit(main("--check" in sys.argv[1:]))
