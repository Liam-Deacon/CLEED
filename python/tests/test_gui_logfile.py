"""The log file of cleed-gui. The module is loaded without the graphical program and without Qt."""

import importlib.util
import logging
import ntpath
import os
import subprocess
import sys
from pathlib import Path

import pytest

GUI = Path(__file__).parents[2] / "src" / "cleed-gui" / "src" / "gui"
if not GUI.is_dir():
    pytest.skip("the sources of cleed-gui are not here", allow_module_level=True)
spec = importlib.util.spec_from_file_location("cleed_gui_logfile", GUI / "logfile.py")
logfile = importlib.util.module_from_spec(spec)
spec.loader.exec_module(logfile)


def write(handler, text):
    logger = logging.Logger("test")
    logger.addHandler(handler)
    logger.error(text)
    handler.close()


@pytest.mark.parametrize(
    "system, environ, expected",
    [
        ("Darwin", {}, "/home/a b/Library/Logs/app"),
        ("Darwin", {"TEMP": "/t", "XDG_STATE_HOME": "/s"}, "/home/a b/Library/Logs/app"),
        ("Linux", {}, "/home/a b/.local/state/app/log"),
        ("Linux", {"XDG_STATE_HOME": "/s"}, "/s/app/log"),
        ("Linux", {"XDG_STATE_HOME": ""}, "/home/a b/.local/state/app/log"),
        ("Linux", {"XDG_STATE_HOME": "relative"}, "/home/a b/.local/state/app/log"),
        ("FreeBSD", {}, "/home/a b/.local/state/app/log"),
    ],
)
@pytest.mark.skipif(os.name == "nt", reason="folders of other systems")
def test_folder(system, environ, expected):
    assert logfile.log_folder("app", system, environ, "/home/a b") == expected


@pytest.mark.parametrize(
    "environ, expected",
    [
        ({"LOCALAPPDATA": r"D:\Local", "TEMP": r"C:\t"}, r"D:\Local\app\Logs"),
        ({}, r"C:\Users\a b\AppData\Local\app\Logs"),
    ],
)
def test_folder_windows(monkeypatch, environ, expected):
    monkeypatch.setattr(logfile.os, "path", ntpath)
    assert logfile.log_folder("app", "Windows", environ, r"C:\Users\a b") == expected


def test_folder_is_created_and_file_is_continued(tmp_path):
    folder = tmp_path / "new" / "folder"
    for text in ("first ångström", "second"):
        write(logfile.file_handler("app", str(folder)), text)
    assert (folder / "app.log").read_text(encoding="utf-8") == "first ångström\nsecond\n"


def test_file_does_not_grow_without_end(tmp_path):
    handler = logfile.file_handler("app", str(tmp_path))
    logger = logging.Logger("test")
    logger.addHandler(handler)
    for _ in range(35):
        logger.error("x" * 100000)
    handler.close()
    assert sorted(file.name for file in tmp_path.iterdir()) == ["app.log", "app.log.1"]
    assert sum(file.stat().st_size for file in tmp_path.iterdir()) <= 2000000


def test_folder_which_cannot_be_created(tmp_path, capsys):
    (tmp_path / "file").write_text("")
    write(logfile.file_handler("app", str(tmp_path / "file" / "log")), "lost")
    assert "no log file is written" in capsys.readouterr().err


def test_file_which_cannot_be_written(tmp_path, capsys):
    (tmp_path / "app.log").mkdir()
    write(logfile.file_handler("app", str(tmp_path)), "lost")
    assert "no log file is written" in capsys.readouterr().err


def test_default_folder_without_temp(tmp_path):
    """The program stopped with KeyError: 'TEMP' on systems without this variable."""
    code = "import sys; sys.path.insert(0, sys.argv[1]); import logfile; print(logfile.file_handler('app').baseFilename)"
    names = {name: value for name, value in os.environ.items() if name in ("SYSTEMROOT", "PATH")}
    home = dict.fromkeys(("HOME", "USERPROFILE", "LOCALAPPDATA", "XDG_STATE_HOME"), str(tmp_path))
    result = subprocess.run(
        [sys.executable, "-B", "-c", code, str(GUI)], env={**names, **home}, capture_output=True, text=True
    )
    assert result.returncode == 0, result.stderr
    assert Path(result.stdout.strip()).is_relative_to(tmp_path)
    assert Path(result.stdout.strip()).is_file()


def test_window_uses_this_module():
    source = (GUI / "MainWindow.py").read_text(encoding="utf-8")
    assert "file_handler(__APP_NAME__)" in source
    assert "FileHandler(os.path" not in source
