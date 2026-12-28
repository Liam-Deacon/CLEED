"""What the workflows of GitHub publish without a person"""

from pathlib import Path

import pytest

WORKFLOWS = sorted((Path(__file__).resolve().parents[2] / ".github" / "workflows").glob("*.y*ml"))


def text(path):
    """The lines without comments."""
    return "\n".join(line.split(" #")[0] for line in path.read_text(encoding="utf-8").splitlines()
                     if not line.lstrip().startswith("#"))


@pytest.mark.parametrize("path", WORKFLOWS, ids=lambda path: path.name)
def test_a_tag_publishes_nothing(path):
    started_by_a_tag = "tags:" in text(path).split("\njobs:")[0]
    publishes = any(word in text(path) for word in ("contents: write", "packages: write"))
    assert not (started_by_a_tag and publishes)
    if "gh-action-pypi-publish" in text(path):  # wheels.yaml builds for a tag, and uploads only if a person asks for it
        assert "inputs.publish" in text(path)


def test_a_prerelease_is_not_the_latest():
    for path in WORKFLOWS:
        for line in text(path).splitlines():
            assert "value=latest" not in line or "!contains(inputs.tag, '-')" in line
