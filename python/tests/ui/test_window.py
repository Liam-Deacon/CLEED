"""Exercise the window with QtTest, a real simulation and controlled child processes."""

import csv
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path
from types import SimpleNamespace

import cleed
import numpy as np
import pytest

pytest.importorskip("PySide6")
os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
from cleed.ui.window import EXAMPLE, Calculation, Window, q  # noqa: E402
from PySide6.QtCore import QRect, Qt  # noqa: E402
from PySide6.QtGui import QAccessible, QColor, QImage, QPalette  # noqa: E402
from PySide6.QtTest import QTest  # noqa: E402


def wait(until):
    """Process events for at most 60 seconds. A first start can be slow, for example with a virus scanner."""
    limit = time.monotonic() + 60
    while not until():
        assert time.monotonic() < limit, "window did not respond"
        QTest.qWait(10)
        time.sleep(0.005)


@pytest.fixture(scope="module")
def app():
    """Use one Qt event dispatcher for all the tests."""
    return q.QApplication.instance() or q.QApplication(["cleed-gui"])


@pytest.fixture
def window(app, monkeypatch):
    """Expose the window and close it even if a test fails."""
    if os.getenv("CLEED_BIN"):
        monkeypatch.setenv("CLEED_PHASE", str(Path(__file__).resolve().parents[3] / "data/phase"))
    view = Window()
    view.show()
    assert QTest.qWaitForWindowExposed(view)
    try:
        yield view
    finally:
        view.close()
        wait(lambda: view.job is None)
        view.deleteLater()
        app.processEvents()


def run(view):
    """Run and wait for the view to handle completion."""
    assert view.run.isEnabled()
    view.run.click()
    wait(lambda: view.job is None)


def save(view, path, monkeypatch):
    """Use the chosen filename instead of a native dialog."""
    monkeypatch.setattr(q.QFileDialog, "getSaveFileName", lambda *a, **k: (str(path), ""))
    (view.csv if path.suffix == ".csv" else view.png).click()


def test_real_example_and_csv(window, tmp_path, monkeypatch):
    """Export every displayed sample of both heights in eV, including beam indices."""
    assert window.samples.rowCount() == 61 and window.result is None
    run(window)
    assert window.result is not None, window.log.toPlainText()
    assert len(window.plot.series) == 2
    path = tmp_path / "Cu résultats.csv"
    save(window, path, monkeypatch)
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == 122
    for part, curves in [(rows[:61], window.result), (rows[61:], window.reference)]:
        assert all("Simulated" in row["series"] for row in part)
        assert all((float(row["h"]), float(row["k"])) == (0, 0) for row in part)
        np.testing.assert_array_equal([float(row["energy_eV"]) for row in part], curves.energy)
        np.testing.assert_array_equal([float(row["intensity"]) for row in part], curves[0, 0])
    assert not np.array_equal(window.reference[0, 0], window.result[0, 0])
    window.beam.setCurrentIndex(1)
    assert len(window.plot.series) == 1
    np.testing.assert_array_equal(window.plot.series[0][2], window.result.intensity[:, 1])


def test_picture(window, tmp_path, monkeypatch):
    """Decode the saved graph and check that it contains several colours."""
    path = tmp_path / "picture.png"
    save(window, path, monkeypatch)
    picture = QImage(str(path))
    assert not picture.isNull()
    assert picture.width() >= window.plot.width()
    assert len({picture.pixel(x, y) for x in range(0, picture.width(), 3)
                for y in range(0, picture.height(), 3)}) > 8


@pytest.mark.parametrize("kind", ["csv", "png"])
def test_confirm_replace(window, tmp_path, monkeypatch, kind):
    """Reject a replacement and then accept one."""
    markup = "&lt;b&gt;" if os.name == "nt" else "<img src=x>"  # Windows has no < or > in file names
    path = tmp_path / f"{markup}.{kind}"
    path.write_bytes(b"previous")
    for answer in [q.QMessageBox.StandardButton.No, q.QMessageBox.StandardButton.Yes]:
        def ask(box, choice=answer):
            assert str(path) in box.text() and box.textFormat() == Qt.TextFormat.PlainText
            assert box.defaultButton() is box.button(q.QMessageBox.StandardButton.No)
            return choice

        monkeypatch.setattr(q.QMessageBox, "exec", ask)
        save(window, path, monkeypatch)
        assert (path.read_bytes() == b"previous") == (answer == q.QMessageBox.StandardButton.No)


def test_open_pair(window, tmp_path, monkeypatch):
    """Choose the two files independently, including spaces and non-ASCII letters."""
    surface = tmp_path / "sur face Å.inp"
    bulk = tmp_path / "métal Ni.bul"
    shutil.copyfile(EXAMPLE, surface)
    shutil.copyfile(EXAMPLE.with_suffix(".bul"), bulk)
    names = iter([surface, bulk])
    monkeypatch.setattr(q.QFileDialog, "getOpenFileName", lambda *a: (str(next(names)), ""))
    window.open.click()
    assert str(surface) in window.source.text() and str(bulk) in window.source.text()
    assert window.reference is None and not window.csv.isEnabled()
    assert window.sites.rowCount() == 3
    run(window)
    assert window.result is not None, window.log.toPlainText()
    assert len(window.plot.series) == 1
    window._load(bulk)
    assert window.result is None and not window.run.isEnabled()
    assert window.sites.rowCount() == 2
    window.example.click()
    assert window.reference is not None


def test_mixed_sites_and_many_atoms(window, tmp_path):
    """Move to the last of 500 sites using the keyboard. Preserve its whole name."""
    site = "Cu_BVH*0.3+Ni_BVH*0.7"
    path = tmp_path / "many.inp"
    path.write_text("".join(f"po: {site} {i % 20} {i // 20} 1.9\n" for i in range(500)))
    window._load(path)
    assert window.sites.rowCount() == 500 and not window.run.isEnabled()
    window.sites.setFocus()
    QTest.keyClick(window.sites, Qt.Key.Key_End, Qt.KeyboardModifier.ControlModifier)
    assert window.sites.currentRow() == window.plot.selected == 499
    assert window.sites.item(499, 1).text() == site
    assert window.sites.columnWidth(1) >= window.sites.fontMetrics().horizontalAdvance(site)
    assert not window.plot.grab().isNull()


def test_result_only(window, tmp_path, monkeypatch):
    """Keep the real energy grid and use the exact column even for nearby beams."""
    path = tmp_path / "beam.res"
    path.write_text("#bi 0 0 0\n#bi 1 0.01 0\n40 1 2\n42 3 4\n51 5 6\n")
    monkeypatch.setattr(cleed.programs, "find_program", lambda _: pytest.fail("started a program"))
    window._load(path)
    assert not window.run.isEnabled() and window.sites.rowCount() == 0
    window.beam.setCurrentIndex(1)
    _, energy, intensity = window.plot.series[0]
    np.testing.assert_array_equal(energy, [40, 42, 51])
    np.testing.assert_array_equal(intensity, [2, 4, 6])


@pytest.mark.parametrize("name,data", [
    ("both.inp", "po: Cu_BVH 0 0 2\npb: Ni_BVH 0 0 0"),
    ("bad.inp", "po: Ni_BVH 0 x 0"),
    ("bad.res", "#bn\n"),
    ("same.res", "#bi 0 1 0\n#bi 1 1 0\n40 1 2\n42 1 2\n"),
    ("invalid.res", "#bi 0 1 0\n40 nan\n42 1\n"),
    ("grid.res", "#bi 0 1 0\n42 1\n40 1\n"),
    ("missing.bul", None),
])
def test_unreadable_selection(window, tmp_path, name, data):
    """Leave the previous file intact and report the cause."""
    path = tmp_path / name
    if data:
        path.write_text(data)
    previous = window.reference
    window._load(path)
    assert window.reference is previous and name in window.log.toPlainText()
    assert "Could not open" in window.state.text()


def child(monkeypatch, *command):
    """Substitute the program and arguments, keeping the worker and its child lifecycle."""
    execute = Calculation._execute

    def start(self, original, **kwargs):
        return execute(self, list(command), **kwargs)

    monkeypatch.setattr(Calculation, "_execute", start)


@pytest.mark.parametrize("script, message", [
    (None, "Could not start"),
    ("import sys; print('bad input', file=sys.stderr); sys.exit(7)", "status 7"),
    ("open('surface.res','w').write('#en 4\\n#bi 0 0 0\\n50 0.1\\n')", "complete result"),
    ("open('surface.res','w').write('#bi 0 0 0\\n50 0.1\\n51 nan\\n')", "invalid intensities"),
])
def test_unsuccessful_run(window, monkeypatch, tmp_path, script, message):
    """Do not replace the previous view on startup, execution or readback errors."""
    if script is None:
        child(monkeypatch, str(tmp_path / "does not exist"))
    else:
        child(monkeypatch, sys.executable, "-c", script)
    previous = window.reference
    run(window)
    assert window.reference is previous and window.result is None
    assert "failed" in window.state.text() and message in window.log.toPlainText()
    if message == "status 7":
        assert "bad input" in window.log.toPlainText()
    assert window.run.isEnabled() and not window.cancel.isEnabled()


def alive(pid):
    """Check the direct child by process ID, including an unreaped Unix child."""
    if os.name == "nt":
        import ctypes

        kernel = ctypes.windll.kernel32
        handle = kernel.OpenProcess(0x100000, False, pid)
        if not handle:
            return False
        try:
            return kernel.WaitForSingleObject(handle, 0) == 258
        finally:
            kernel.CloseHandle(handle)
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    return True


def tab_order(window):
    """Follow Tab through one cycle, checking each control's accessible name."""
    window.source.setFocus()
    found = set()
    for _ in range(25):
        widget = window.focusWidget()
        assert widget and widget.accessibleName()
        found.add(widget)
        QTest.keyClick(widget, Qt.Key.Key_Tab)
        if window.focusWidget() == window.source:
            break
    return found


@pytest.mark.parametrize("ignore,close", [(False, False), (True, False), (True, True)])
def test_cancel(window, tmp_path, monkeypatch, ignore, close):
    """A child can leave a complete file and still be cancelled before it exits."""
    controls = set(window.findChildren(q.QPushButton)) | {
        window.sites, window.beam, window.samples, window.source, window.log,
    }
    reached = tab_order(window)
    pid_file = tmp_path / "child"
    script = f"""
from pathlib import Path
import os, signal, time
if {ignore}:
    signal.signal(signal.SIGTERM, signal.SIG_IGN)
Path("surface.res").write_text("#bi 0 0 0\\n50 0.1\\n51 0.2\\n")
Path({str(pid_file)!r}).write_text(str(os.getpid()))
time.sleep(120)  # longer than wait() allows
"""
    execute = Calculation._execute
    child(monkeypatch, sys.executable, "-c", script)
    previous = window.reference
    window.run.click()
    wait(lambda: pid_file.exists() and pid_file.stat().st_size)
    pid = int(pid_file.read_text())
    assert alive(pid)
    assert not window.open.isEnabled() and not window.run.isEnabled()
    reached |= tab_order(window)
    if close:
        window.close()
    else:
        QTest.keyClick(window.cancel, Qt.Key.Key_Space)
    wait(lambda: window.job is None)
    assert not alive(pid)
    assert window.reference is previous and window.result is None
    assert window.isVisible() != close
    assert controls <= reached
    if not close:
        assert "Cancelled" in window.state.text() and window.run.isEnabled()
        monkeypatch.setattr(Calculation, "_execute", execute)
        run(window)
        assert window.result is not None


@pytest.mark.parametrize("dark", [False, True], ids=["light", "dark"])
def test_window_picture(window, app, tmp_path, dark):
    """Capture the worked example with the two simulated curves."""
    old = app.palette()
    try:
        palette = QPalette()
        role = QPalette.ColorRole
        for group, light, night in [(role.Window, "#eef2f6", "#222a35"), (role.Base, "#ffffff", "#161d27"),
                                    (role.Button, "#f9fbfd", "#374354"), (role.Mid, "#94a3b8", "#72869c"),
                                    (role.ButtonText, "#182335", "#eef5fb"), (role.Text, "#182335", "#eef5fb"),
                                    (role.WindowText, "#182335", "#eef5fb")]:
            palette.setColor(group, QColor(night if dark else light))
        palette.setColor(QPalette.ColorGroup.Disabled, role.ButtonText, QColor("#929ba7"))
        app.setPalette(palette)
        run(window)
        assert len(window.plot.series) == 2
        if "CLEED_PHASE" in os.environ:
            assert os.environ["CLEED_PHASE"] not in window.log.toPlainText()
        window.open.setFocus()
        QTest.qWait(50)
        assert window.grab().save(str(tmp_path / ("dark.png" if dark else "light.png")))
    finally:
        app.setPalette(old)


def test_stop_after_previous_run(window, monkeypatch):
    """Discard a late result and retain the previous beam, series and data."""
    run(window)
    window.beam.setCurrentIndex(2)
    previous = window.result
    child(monkeypatch, sys.executable, "-c", "open('surface.res','w').write('#bi 0 0 0\\n50 0.1\\n51 0.2\\n')")
    window.run.click()
    # The worker has finished but the window has not handled its queued signal.
    assert window.job.wait(60000)
    window.cancel.click()
    wait(lambda: window.job is None)
    assert window.result is previous and window.beam.currentIndex() == 2
    assert "Cancelled" in window.state.text()


def test_open_result(window, monkeypatch):
    """A result alone shows its curves and does not ask for a calculation."""
    monkeypatch.setattr(q.QFileDialog, "getOpenFileName", lambda *a: (str(EXAMPLE.with_suffix(".res")), ""))
    window.open.click()
    assert window.state.text() == "Viewing a calculated result."
    assert len(window.plot.series) == 1 and window.csv.isEnabled() and not window.run.isEnabled()


def test_failed_save(window, tmp_path, monkeypatch):
    """A missing destination folder must give a visible error."""
    errors = []
    monkeypatch.setattr(q.QMessageBox, "exec", lambda box: errors.append(box.text().splitlines()[0]))
    save(window, tmp_path / "absent" / "curves.csv", monkeypatch)
    assert errors == ["Could not save the file"]


def test_missing_program(window, monkeypatch, tmp_path):
    """Viewing a file needs no solver."""
    monkeypatch.setenv("CLEED_BIN", str(tmp_path))
    window.example.click()
    assert "not found" in window.log.toPlainText()
    assert not window.run.isEnabled() and window.csv.isEnabled()


def test_override_for_simulation(window, tmp_path, monkeypatch):
    """Do not silently substitute other phase shifts for those of the package."""
    from cleed.ui import window as module

    program = cleed.find_program("cleed_nsym")
    monkeypatch.setattr(module, "packaged_program", lambda _: program)
    monkeypatch.setenv("CLEED_PHASE", str(tmp_path))
    window.example.click()
    assert not window.run.isEnabled() and "CLEED_PHASE" in window.state.text()


def test_launcher(app):
    """Start the real entry function in a fresh process and close via the event loop."""
    script = """
from cleed.ui import main
from cleed.ui.window import Window
from PySide6.QtCore import QTimer
show = Window.show
def display(self):
    show(self)
    print(self.samples.rowCount())
    QTimer.singleShot(100, self.close)
Window.show = display
raise SystemExit(main())
"""
    result = subprocess.run([sys.executable, "-c", script], timeout=60, capture_output=True, text=True, check=False)
    assert result.returncode == 0, result.stderr
    assert result.stdout.strip() == "61"


def test_status_is_read(window):
    """A screen reader gets the message itself, not only the name of the line."""
    line = QAccessible.queryAccessibleInterface(window.state)
    first = line.text(QAccessible.Text.Name)
    assert first
    assert first == window.state.text()
    window._load(Path("missing.bul"))
    assert window.state.text() != first
    assert line.text(QAccessible.Text.Name) == window.state.text()


@pytest.mark.parametrize("screen,size", [((1280, 672), (1050, 632)), ((2560, 1400), (1050, 760))])
def test_window_fits_screen(app, monkeypatch, screen, size):
    """Leave room for the title bar, for example at 150 % on a screen of 1920 x 1080 pixels."""
    area = QRect(0, 0, *screen)
    monkeypatch.setattr(Window, "screen", lambda _: SimpleNamespace(availableGeometry=lambda: area))
    view = Window()
    view.show()
    QTest.qWait(100)  # the layout can make a shown window larger than asked for
    assert (view.width(), view.height()) == size
    view.close()
    view.deleteLater()


@pytest.mark.parametrize("display,status", [(None, 2), ("DISPLAY", 99), ("WAYLAND_DISPLAY", 99),
                                            ("WAYLAND_SOCKET", 99), ("QT_QPA_PLATFORM", 99)])
def test_no_display(display, status):
    """Say what is missing on Linux instead of the abort of Qt. Status 99 stands for an opened window."""
    script = """
import sys
from PySide6 import QtWidgets
from cleed.ui import main
def opened(*_):
    raise SystemExit(99)
QtWidgets.QApplication = opened
sys.platform = "linux"
raise SystemExit(main())
"""
    env = {key: value for key, value in os.environ.items()
           if key not in ("DISPLAY", "WAYLAND_DISPLAY", "WAYLAND_SOCKET", "QT_QPA_PLATFORM")}
    if display:
        env[display] = "offscreen"
    result = subprocess.run([sys.executable, "-c", script], env=env, timeout=60, capture_output=True, text=True,
                            check=False)
    assert result.returncode == status, result.stderr
    assert ("needs a display" in result.stderr) == (status == 2)


def test_folder_with_accent(window, tmp_path, monkeypatch):
    """Show and hide the phase shift folder by its name, also with letters such as é."""
    program = cleed.find_program("cleed_nsym")
    packaged = cleed.programs.environment_for("cleed_nsym", program, cleed.find_program)["CLEED_PHASE"]
    phase = tmp_path / "phase é"
    phase.mkdir()
    for name in ("Cu_BVH.phs", "Ni_BVH.phs"):
        shutil.copyfile(Path(packaged) / name, phase / name)
    monkeypatch.setenv("CLEED_PHASE", str(phase))
    surface, bulk = tmp_path / "a.inp", tmp_path / "a.bul"
    shutil.copyfile(EXAMPLE, surface)
    shutil.copyfile(EXAMPLE.with_suffix(".bul"), bulk)
    window._load(surface, bulk)
    run(window)
    log = window.log.toPlainText()
    assert window.result is not None, log
    assert 'in file "CLEED_PHASE' in log
    assert "phase é" not in log.partition("Solver output")[2]
    assert "Ã" not in log


def test_window_without_screen(app, monkeypatch):
    """Qt can report no screen, for example in a macOS session without access to the desktop."""
    monkeypatch.setattr(Window, "screen", lambda _: None)
    view = Window()
    assert (view.width(), view.height()) == (1050, 760)
    view.deleteLater()


def messages_of_child(window, monkeypatch, tmp_path, phase, output):
    """Run a program which writes these bytes, with CLEED_PHASE set to phase. Return the messages."""
    monkeypatch.setenv("CLEED_PHASE", phase)
    for suffix in (".inp", ".bul"):
        shutil.copyfile(EXAMPLE.with_suffix(suffix), tmp_path / f"a{suffix}")
    window._load(tmp_path / "a.inp", tmp_path / "a.bul")
    child(monkeypatch, sys.executable, "-c", f"import sys; sys.stdout.buffer.write({output!r})")
    run(window)
    return window.log.toPlainText()


def test_folder_name_in_both_encodings(window, monkeypatch, tmp_path):
    """Hide the folder written as UTF-8 and with a Windows code page, but not a longer name."""
    phase = str(tmp_path / "phase é€")
    utf8 = [f'utf-8 "{phase}{os.sep}Ni.phs"', f"at the end {phase}", f"longer {phase}-old", f"longer {phase}.bak",
            f"stop {phase}.", f"other /backup{phase}"]
    output = "\n".join(utf8).encode("utf-8") + f"\ncode page {phase}/Cu.phs\nlast {phase}".encode("cp1252")
    log = messages_of_child(window, monkeypatch, tmp_path, phase, output)
    for text in (f'utf-8 "CLEED_PHASE{os.sep}Ni.phs"', "code page CLEED_PHASE/Cu.phs", "at the end CLEED_PHASE\n",
                 "last CLEED_PHASE\nCalculation failed", "stop CLEED_PHASE.\n", "-old", ".bak"):
        assert text in log
    assert log.count("CLEED_PHASE") == 5
    assert "/backupCLEED" not in log


def test_top_folder_is_not_replaced(window, monkeypatch, tmp_path):
    """Every path contains the top folder, so the messages stay as they are."""
    top = os.path.abspath(os.sep)
    line = f"error {top} and {top}tmp{os.sep}file"
    log = messages_of_child(window, monkeypatch, tmp_path, top, line.encode())
    assert line in log
    assert "CLEED_PHASE" not in log


def test_folder_name_not_utf8(window, monkeypatch, tmp_path):
    """Qt would give the program another name, so say what to do and start nothing."""
    log = messages_of_child(window, monkeypatch, tmp_path, str(tmp_path / "bad-\udcff"), b"started")
    assert "cannot be written as UTF-8" in log
    assert "started" not in log
    assert "failed" in window.state.text()
    assert window.run.isEnabled()
