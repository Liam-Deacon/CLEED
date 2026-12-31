"""The notebooks in examples/notebooks and the tool which runs them."""

import importlib.util
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
NOTEBOOKS = sorted((ROOT / "examples" / "notebooks").glob("*.ipynb"))


def tool():
    spec = importlib.util.spec_from_file_location("run_notebooks", ROOT / "doc" / "tools" / "run_notebooks.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def notebook(*outputs):
    return {"cells": [{"cell_type": "code", "outputs": list(outputs)}]}


def text(value):
    return {"output_type": "stream", "name": "stdout", "text": value}


def figure(value):
    return {"output_type": "display_data", "data": {"image/png": value}, "metadata": {}}


@pytest.mark.parametrize(
    "first, second",
    [
        ([text("R factor 0.248\n")], [text("R factor 0.249\n")]),  # the last digit, which --check allows
        ([figure("abc")], [figure("abd")]),
        ([figure("abc")], []),
    ],
)
def test_a_second_run_must_give_the_same(first, second):
    assert tool().repeated(notebook(*first), notebook(*second))


def test_what_may_differ_between_two_runs():
    """The kernel may split the printed text, and each widget gets a new number."""
    widget = [{"output_type": "display_data", "data": {"application/vnd.jupyter.widget-view+json": {"model_id": n}}}
              for n in "ab"]
    assert not tool().repeated(
        notebook(text("a\nb\n"), widget[0]), notebook(text("a\n"), text("b\n"), widget[1])
    )


def test_the_tool_repeats_notebooks_which_exist():
    names = {path.name for path in NOTEBOOKS}
    assert tool().REPEAT and set(tool().REPEAT) <= names


def test_check_reports_a_second_run_which_differs(tmp_path, monkeypatch):
    nbformat = pytest.importorskip("nbformat")
    module = tool()

    def made(value, stream="stdout"):
        output = nbformat.v4.new_output("display_data", data={"image/png": value})
        return nbformat.v4.new_notebook(cells=[nbformat.v4.new_code_cell(outputs=[
            nbformat.v4.new_output("stream", text="1\n"),
            nbformat.v4.new_output("stream", name=stream, text=""), output])])

    nbformat.write(made("saved"), tmp_path / module.REPEAT[0])
    monkeypatch.setattr(module, "FOLDER", tmp_path)
    for second, problem in ((made("first"), False), (made("second"), True), (made("first", "stderr"), True)):
        runs = iter([made("first"), second])
        monkeypatch.setattr(module, "run", lambda path, runs=runs: next(runs))
        assert module.main(check=True) == problem
