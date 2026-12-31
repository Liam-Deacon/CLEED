"""Inspect CLEED files and run one structure at a time."""

from __future__ import annotations

import csv
import io
import os
from importlib.metadata import PackageNotFoundError, distribution
from pathlib import Path

import numpy as np
import PySide6
from PySide6 import QtWidgets as q
from PySide6.QtCore import QIODevice, QSaveFile, QSize, Qt, qVersion

from .. import CleedError, Curves, InputFile, find_program
from .._fit_curves import checked
from ..programs import environment_for, packaged_program
from .plot import Plot
from .run import Calculation

EXAMPLE = Path(__file__).parent / "example" / "demo.inp"


def _table(name):
    table = q.QTableWidget()
    table.setAccessibleName(name)
    table.setEditTriggers(q.QAbstractItemView.EditTrigger.NoEditTriggers)
    table.setSelectionBehavior(q.QAbstractItemView.SelectionBehavior.SelectRows)
    table.setSelectionMode(q.QAbstractItemView.SelectionMode.SingleSelection)
    table.setTabKeyNavigation(False)
    table.setTextElideMode(Qt.TextElideMode.ElideNone)
    return table


def _fill(table, headers, rows):
    table.clearContents()
    table.setColumnCount(len(headers))
    table.setHorizontalHeaderLabels(headers)
    table.setRowCount(len(rows))
    for r, row in enumerate(rows):
        for c, value in enumerate(row):
            table.setItem(r, c, q.QTableWidgetItem(str(value)))
    table.resizeColumnsToContents()
    table.setCurrentCell(0, 0)


def _message(parent, title, text, buttons=q.QMessageBox.StandardButton.Ok):
    """Show a file name as it is, never as formatted text. A question starts at No."""
    box = q.QMessageBox(parent)
    box.setTextFormat(Qt.TextFormat.PlainText)
    box.setText(f"{title}\n\n{text}")  # macOS shows no window title.
    box.setStandardButtons(buttons)
    if buttons & q.QMessageBox.StandardButton.No:
        box.setDefaultButton(q.QMessageBox.StandardButton.No)
    return box.exec()


def _licences():
    try:
        folder = distribution("cleed")
        paths = [str(folder.locate_file(f)) for f in folder.files or ()
                 if f.name in ("COPYING", "COPYING.LESSER", "QT-NOTICES.txt")]
    except PackageNotFoundError:
        paths = ["See COPYING, COPYING.LESSER and QT-NOTICES.txt in the source folder."]
    _message(None, "Licences", f"CLEED · GPL version 3 or later\n"
             f"Qt {qVersion()} and PySide6 {PySide6.__version__} · LGPL version 3\n\n" + "\n".join(paths))


class Window(q.QWidget):
    """Inspect sites in angstrom and calculated intensities at energies in eV."""

    def __init__(self):
        super().__init__()
        self.setWindowTitle("CLEED   ·   Surface and diffraction")
        size, screen = QSize(1050, 760), self.screen()
        if screen:  # leave room for the title bar, which is outside of the window
            size = size.boundedTo(screen.availableGeometry().size() - QSize(0, 40))
        self.resize(size)
        self.job = None
        self.closing = False
        layout = q.QVBoxLayout(self)
        bar = q.QHBoxLayout()
        layout.addLayout(bar)

        def button(name, action):
            widget = q.QPushButton(name)
            widget.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
            widget.setAccessibleName(name.replace("&", ""))
            widget.clicked.connect(action)
            bar.addWidget(widget)
            return widget

        self.open = button("&Open…", self._open)
        self.example = button("Simulated &example", lambda: self._load(EXAMPLE))
        bar.addSpacing(18)
        self.run = button("&Run", self._start)
        self.cancel = button("&Cancel", self._cancel)
        bar.addStretch()
        self.csv = button("Export C&SV…", lambda: self._export("csv"))
        self.png = button("Save &PNG…", lambda: self._export("png"))
        button("&Licences", _licences)
        self.source = q.QLineEdit(readOnly=True)
        self.source.setAccessibleName("Input files")
        layout.addWidget(self.source)
        self.plot = Plot()
        layout.addWidget(self.plot, 3)
        row = q.QHBoxLayout()
        layout.addLayout(row)
        row.addWidget(q.QLabel("Sites in Å    •  surface     ○  bulk     ◎  selection"))
        row.addStretch()
        row.addWidget(q.QLabel("Beam (h, k)"))
        self.beam = q.QComboBox()
        self.beam.setAccessibleName("Beam indices h and k")
        self.beam.currentIndexChanged.connect(self._select)
        row.addWidget(self.beam)
        tables = q.QHBoxLayout()
        layout.addLayout(tables, 1)
        self.sites = _table("Sites in angstrom")
        self.sites.currentCellChanged.connect(self._highlight)
        self.samples = _table("Energy in eV and intensity relative to the incident beam")
        tables.addWidget(self.sites)
        tables.addWidget(self.samples)
        self.state = q.QLabel()
        self.state.setTextFormat(Qt.TextFormat.PlainText)
        self.state.setAccessibleDescription("Calculation status")  # the name is the message
        layout.addWidget(self.state)
        self.log = q.QPlainTextEdit(readOnly=True, tabChangesFocus=True)
        self.log.setAccessibleName("Files and solver messages")
        self.log.setMaximumHeight(80)
        layout.addWidget(self.log)
        self.files, self.reference, self.result = {}, None, None
        self.name = "Open a CLEED file"
        self._refresh()
        self._load(EXAMPLE)

    def _open(self):
        path, _ = q.QFileDialog.getOpenFileName(self, "Open a structure or calculated result", "",
                                                "CLEED (*.inp *.bul *.res)")
        if not path:
            return
        path = Path(path)
        if path.suffix.lower() == ".res" or path == EXAMPLE:
            return self._load(path)
        suffix = ".bul" if path.suffix.lower() == ".inp" else ".inp"
        other, _ = q.QFileDialog.getOpenFileName(self, "Choose the companion or cancel to view one file",
                                                 str(path.with_suffix(suffix)), f"Companion (*{suffix})")
        self._load(path, Path(other) if other else None)

    def _load(self, path, other=None):
        demo = path == EXAMPLE
        if demo:
            other = path.with_suffix(".bul")
        paths = [path, other] if other else [path]
        files, sites = {}, []
        result = reference = None
        file = path
        try:
            for file in paths:
                key = file.suffix.lower()
                if key == ".res" and len(paths) == 1:
                    result = checked(Curves.read(file), theory=True)
                    continue
                if key not in (".inp", ".bul") or key in files:
                    raise ValueError("Choose one .inp and one .bul file, or a single .res file.")
                data = files[key] = InputFile.read(file)
                surface = key == ".inp"
                atoms = data.atoms
                if ("pb" if surface else "po") in data or not atoms:
                    raise ValueError("Use separate .inp (po) and .bul (pb) files with at least one site each.")
                for a in atoms:
                    if not np.isfinite([a.x, a.y, a.z]).all():
                        raise ValueError(f"Invalid coordinates for {a.name}")
                    sites.append(("Surface" if surface else "Bulk", a))
            if demo:
                file = path.with_suffix(".res")
                reference = checked(Curves.read(file), theory=True)
                if reference.beams != [(0, 0)]:
                    raise ValueError("The simulated reference needs beam (0, 0).")
        except (OSError, ValueError, IndexError) as error:
            self.state.setText("Could not open the selection. Check the files below.")
            self.log.setPlainText(f"{file}\n{error}")
            return
        self.files, self.reference, self.result = files, reference, result
        self.name = "Simulated example   ·   Cu on Ni" if demo else path.name
        self.label = "Simulated run  1.90 Å" if demo else "Calculated"
        self.source.setText("   |   ".join(p.name if demo else str(p) for p in paths))
        self.source.setCursorPosition(0)
        self.plot.sites = sites
        _fill(self.sites, ["Layer", "Site", "x", "y", "z"], [(s, a.name, a.x, a.y, a.z) for s, a in sites])
        self._refresh()
        self.state.setText("Ready to calculate." if len(files) == 2 else "Viewing a calculated result." if result
                           else "Viewing one file. Open a pair to calculate.")
        self.log.clear()
        if len(files) == 2:
            try:
                program = find_program("cleed_nsym")
                phase = environment_for("cleed_nsym", program, find_program).get("CLEED_PHASE", "solver default")
                self.log.setPlainText(f"Program   {program}\nPhase shifts   {phase}")
                installed = packaged_program("cleed_nsym")
                if demo and installed and (not os.path.samefile(program, installed) or
                                           Path(phase).resolve() != Path(installed).resolve().parents[1] / "phase"):
                    self.run.setEnabled(False)
                    self.state.setText("Unset CLEED_BIN and CLEED_PHASE to run the packaged simulation.")
            except (CleedError, OSError) as error:
                self.state.setText("Solver unavailable. Check the program folder.")
                self.log.setPlainText(str(error))
                self.run.setEnabled(False)

    def _highlight(self, row):
        self.plot.selected = row
        self.plot.update()

    def _busy(self, active):
        self.open.setEnabled(not active)
        self.example.setEnabled(not active)
        self.run.setEnabled(not active and len(self.files) == 2)
        self.cancel.setEnabled(active)

    def _refresh(self):
        self._busy(False)
        curves = self.result or self.reference
        self.beam.clear()
        self.beam.setEnabled(bool(curves))
        self.csv.setEnabled(bool(curves))
        self.png.setEnabled(bool(self.files or curves))
        self.plot.series = []
        self.plot.title = self.name
        self.samples.clear()
        self.samples.setRowCount(0)
        if curves:
            self.beam.addItems([str(beam) for beam in curves.beams])
            if self.reference and (0, 0) in curves.beams:
                self.beam.setCurrentIndex(curves.beams.index((0, 0)))
        self.plot.update()

    def _select(self, index):
        if index < 0:
            return
        beam = (self.result or self.reference).beams[index]
        self.plot.title = f"{self.name}   ·   Beam {beam}"
        self.plot.series = []
        if self.result:
            self.plot.series.append((self.label, self.result.energy, self.result.intensity[:, index]))
        if self.reference and beam in self.reference.beams:
            self.plot.series.append(("Simulated reference  2.10 Å", self.reference.energy, self.reference[beam]))
        _fill(self.samples, ["Series", "Energy (eV)", "Intensity"],
              [(label, e, v) for label, x, y in self.plot.series for e, v in zip(x, y)])
        self.plot.update()

    def _start(self):
        self.job = Calculation(self.files[".inp"], self.files[".bul"])
        self.job.finished.connect(self._finished)
        self.job.progress.connect(self._progress)
        self.stopped = False
        self._busy(True)
        self.cancel.setFocus()
        self.state.setText("Calculating intensities… The previous view stays until a full result is ready.")
        self.job.start()

    def _progress(self, message):
        if self.job and not self.stopped:
            self.state.setText(message)

    def _cancel(self):
        self.stopped = True
        self.cancel.setEnabled(False)
        self.state.setText("Stopping the calculation…")
        self.job.requestInterruption()

    def _finished(self):
        job, self.job = self.job, None
        job.wait()
        if self.closing:
            self.close()
            return
        self._busy(False)
        if self.stopped:
            self.state.setText("Cancelled. Previous view kept.")
        elif job.result is None:
            self.state.setText("Calculation failed. Previous view kept. Check the solver messages.")
        else:
            self.result = job.result
            self._refresh()
            self.state.setText(f"Calculation complete. {len(self.result.beams)} beams at {len(self.result.energy)} energies.")
        self.log.setPlainText(job.messages.strip())
        if job.result is None:
            self.log.verticalScrollBar().setValue(self.log.verticalScrollBar().maximum())
        self.run.setFocus()

    def closeEvent(self, event):
        """Wait for the worker to reap its child before closing."""
        if self.job:
            self.closing = True
            self._cancel()
            event.ignore()
        else:
            event.accept()

    def _export(self, kind):
        path, _ = q.QFileDialog.getSaveFileName(self, "Save displayed data" if kind == "csv" else "Save picture",
                                                f"cleed.{kind}", f"{kind.upper()} (*.{kind})",
                                                options=q.QFileDialog.Option.DontConfirmOverwrite)
        if not path:
            return
        if not path.lower().endswith("." + kind):
            path += "." + kind
        if os.path.islink(path):
            _message(self, "Link selected", "Choose a file instead of a symbolic link.")
            return
        choices = q.QMessageBox.StandardButton
        if os.path.lexists(path) and _message(self, "Replace file?", f"Replace {path}?",
                                              choices.Yes | choices.No) != choices.Yes:
            return
        output = QSaveFile(path)
        ok = output.open(QIODevice.OpenModeFlag.WriteOnly)
        if ok and kind == "csv":
            text = io.StringIO()
            writer = csv.writer(text)
            writer.writerow(["series", "h", "k", "energy_eV", "intensity"])
            beam = (self.result or self.reference).beams[self.beam.currentIndex()]
            for label, x, y in self.plot.series:
                writer.writerows((label, *beam, e, v) for e, v in zip(x, y))
            data = text.getvalue().encode()
            ok = output.write(data) == len(data)
        elif ok:
            ok = self.plot.grab().save(output, "PNG")
        if not ok or not output.commit():
            _message(self, "Could not save the file", output.errorString())
