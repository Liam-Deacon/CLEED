"""tools/compare_results.py, tools/check_version.py, and packaging/draft.sh with the workflows which call it"""

import importlib.util
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "tools" / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


RESULT = """#en 2 50.0 54.0 4.0
#bn 3
#bi 0 0.000000 0.000000 0
50.00 {} 1.000000e-03 0.000000e+00
54.00 2.000000e-01 1.000000e-08 0.000000e+00
"""


@pytest.mark.parametrize(
    "text, equal",
    [
        (RESULT.format("1.000000e-01"), True),
        ("#ts another time\n" + RESULT.format("1.000001e-01"), True),  # the last digit
        (RESULT.format("1.000003e-01"), False),
        (RESULT.format("1.000000e-01").replace("1.000000e-08", "1.003000e-08"), True),  # hardly any intensity
        (RESULT.format("1.000000e-01").replace("1.000000e-03", "1.000010e-03"), False),
        (RESULT.format("0.000000e+00"), False),
        (RESULT.format("1.000000e-01").replace("54.00 2", "55.00 2"), False),
        (RESULT.format("1.000000e-01").replace("#bi 0 0.0", "#bi 0 1.0"), False),
        (RESULT.format("1.000000e-01").replace(" 0.000000e+00\n54", "\n54"), False),
        (RESULT.format("1.000000e-01").rsplit("54.00", 1)[0], False),
    ],
)
def test_compare_results(tmp_path, text, equal):
    tool = load("compare_results")
    (tmp_path / "a.res").write_text(RESULT.format("1.000000e-01"))
    (tmp_path / "b.res").write_text(text)
    assert (tool.difference(tool.read(tmp_path / "a.res"), tool.read(tmp_path / "b.res")) <= tool.LIMIT) == equal


def curve(one, two):
    return f"#en 2 50.0 54.0 4.0\n#bn 1\n#bi 0 0.0 0.0 0\n50.00 {one}\n54.00 {two}\n"


@pytest.mark.parametrize(
    "one, two, equal",
    [
        (curve("0.0", "0.0"), curve("0.0", "0.0"), True),
        (curve("0.0", "0.0"), curve("0.0", "1.0e-10"), False),
        (curve("0.0", "1.0e-10"), curve("0.0", "0.0"), False),
        (curve("-1.0", "-1.0"), curve("-1.0", "-2.0"), False),
        (curve("0.5", "0.0"), curve("0.5", "0.0"), True),
    ],
    ids=["zero", "new", "gone", "negative", "half"],
)
def test_compare_curves_which_are_zero(tmp_path, one, two, equal):
    tool = load("compare_results")
    (tmp_path / "a.res").write_text(one)
    (tmp_path / "b.res").write_text(two)
    assert (tool.difference(tool.read(tmp_path / "a.res"), tool.read(tmp_path / "b.res")) <= tool.LIMIT) == equal


@pytest.mark.parametrize("value", ["inf", "-inf", "nan", "1e999"])
def test_compare_results_which_are_not_finite(tmp_path, value):
    (tmp_path / "a.res").write_text(curve(value, "0.5"))
    (tmp_path / "b.res").write_text(curve("0.5", "0.5"))
    for one, two in (("a", "b"), ("b", "a"), ("a", "a")):
        result = subprocess.run([sys.executable, ROOT / "tools" / "compare_results.py", f"{one}.res", f"{two}.res"],
                                cwd=tmp_path, capture_output=True, text=True)
        assert result.returncode == 1 and "a.res: a number is not finite" in result.stderr


def test_compare_results_without_intensities(tmp_path):
    (tmp_path / "a.res").write_text("#en 0\n")
    with pytest.raises(SystemExit, match="no intensities"):
        load("compare_results").read(tmp_path / "a.res")


def test_version(tmp_path):
    tool = load("check_version")
    assert tool.errors(ROOT) == []
    (tmp_path / tool.PORT).parent.mkdir(parents=True)
    (tmp_path / tool.PORT).write_text(json.dumps({"version-semver": "1.2.3"}))
    (tmp_path / "VERSION").write_text("1.2.3\n")
    assert tool.errors(tmp_path, "1.2.3") == []
    assert len(tool.errors(tmp_path, "v1.2.3")) == 1
    (tmp_path / "VERSION").write_text("1.3\n")
    assert len(tool.errors(tmp_path)) == 2


FAKE_GH = """#!{python}
import json, os, sys
folder = os.environ["FAKE_GH"]
state = json.load(open(folder + "/state.json"))
arguments = sys.argv[1:]
if arguments[0] == "api" and "/commits/" in arguments[1]:
    print(state.get("tagged") or '{{"message": "No commit found"}}')
    sys.exit(not state.get("tagged"))
elif arguments[0] == "api" and arguments[-1].startswith(".["):
    print("\\n".join(state["releases"]))
elif arguments[0] == "api":
    base = arguments[1].split("/compare/")[1].split("...")[0]
    print("ahead" if base in state["master"] else "diverged")
elif arguments[:2] == ["release", "view"]:
    print("old.zip")
else:
    open(folder + "/calls", "a").write(" ".join(arguments[1:]) + "\\n")
"""
NEW, OLD, OTHER = "a" * 40, "b" * 40, "c" * 40


@pytest.mark.skipif(sys.platform == "win32", reason="release.yaml runs on Linux")
@pytest.mark.parametrize(
    "tag, state, calls",
    [
        ("v1.2.3", {}, ["create v1.2.3 --draft --prerelease=false --target NEW"]),
        ("v1.2.3-rc.1", {}, ["create v1.2.3-rc.1 --draft --prerelease=true --target NEW"]),
        # the draft of release-drafter.yaml, and the one of an earlier run
        *[("v1.2.3", {"releases": ["draft " + target]}, ["delete-asset v1.2.3 old.zip --yes",
           "edit v1.2.3 --draft --prerelease=false --target NEW", "upload v1.2.3 -- cleed.zip"])
          for target in ("master", "refs/heads/master", OLD)],
        ("v1.2.3", {"releases": ["draft feature"]}, "a draft of v1.2.3 for feature"),
        ("v1.2.3", {"releases": ["draft " + OTHER]}, "a draft of v1.2.3 for " + OTHER),
        ("v1.2.3", {"releases": ["draft master", "draft feature"]}, "a draft of v1.2.3 for feature"),
        ("v1.2.3", {"releases": ["draft master", "draft master"]}, "several drafts of v1.2.3"),
        ("v1.2.3", {"releases": ["public master"]}, "already public"),
        ("v1.2.3", {"tagged": OLD}, "belongs to another commit"),
        ("v1.2.3", {"tagged": NEW}, ["create v1.2.3 --draft --prerelease=false --target NEW"]),
    ],
)
def test_draft_of_a_release(tmp_path, tag, state, calls):
    (tmp_path / "gh").write_text(FAKE_GH.format(python=sys.executable))
    (tmp_path / "gh").chmod(0o755)
    (tmp_path / "state.json").write_text(json.dumps({"releases": [], "master": [OLD, NEW], **state}))
    (tmp_path / "files").mkdir()
    (tmp_path / "files" / "cleed.zip").write_text("")
    result = subprocess.run(
        [ROOT / "packaging" / "draft.sh", tag, NEW], cwd=tmp_path / "files", capture_output=True, text=True,
        env={"PATH": f"{tmp_path}{os.pathsep}{os.environ['PATH']}", "FAKE_GH": str(tmp_path), "GH_REPO": "a/b"})
    done = tmp_path / "calls"
    if isinstance(calls, str):  # an error, and nothing was changed
        assert result.returncode == 1 and calls in result.stdout and not done.exists()
    else:
        assert result.returncode == 0, result.stdout + result.stderr
        lines = done.read_text().replace(NEW, "NEW").splitlines()
        assert len(lines) == len(calls) and all(line.startswith(call) for line, call in zip(lines, calls))


def test_only_master_changes_releases():
    text = (ROOT / ".github" / "workflows" / "release.yaml").read_text(encoding="utf-8")
    check, rest = text.split("actions/checkout", 1)
    assert "if: github.ref != 'refs/heads/master'" in check
    assert "packaging/draft.sh" in rest and "gh release edit" not in rest.split("publish:")[0]
    text = (ROOT / ".github" / "workflows" / "release-drafter.yaml").read_text(encoding="utf-8")
    assert "if: github.ref == 'refs/heads/master'" in text
