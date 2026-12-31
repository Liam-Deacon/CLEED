"""One calculation per worker. Only its direct child can be stopped."""

import os
import re

from PySide6.QtCore import QProcess, QProcessEnvironment, QThread, Signal

from .. import CleedError, calculate
from .._fit_curves import checked


class Calculation(QThread):
    """Calculate intensities relative to the incident beam, at energies in eV."""

    progress = Signal(str)

    def __init__(self, surface, bulk):
        super().__init__()
        self.surface, self.bulk = surface, bulk
        self.result = None
        self.messages = ""

    def run(self):
        """Read and check the result before notifying the window via finished."""
        try:
            curves = calculate(self.surface, self.bulk, _execute=self._execute)
            self.result = checked(curves, theory=True)
        except Exception as error:  # exceptions must not escape a Qt thread
            self.messages += f"\nCalculation failed. {error}"

    def _execute(self, command, *, cwd, env):
        phase = env.get("CLEED_PHASE", "")
        try:
            phase.encode()
        except UnicodeEncodeError:  # Qt would give the program another name
            raise CleedError("The name of the phase shift folder cannot be written as UTF-8. Rename the folder, "
                             "or set CLEED_PHASE to a copy of it with another name.") from None
        process = QProcess()
        environment = QProcessEnvironment()
        for key, value in env.items():
            environment.insert(key, value)
        process.setProcessEnvironment(environment)
        process.setWorkingDirectory(str(cwd))
        process.setStandardInputFile(QProcess.nullDevice())
        process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        if self.isInterruptionRequested():
            raise CleedError("Cancelled")
        process.start(command[0], command[1:])
        if not process.waitForStarted():
            raise CleedError(f"Could not start {command[0]}. {process.errorString()}")
        notices = {}
        pending = ""
        while process.state() != QProcess.ProcessState.NotRunning:
            if self.isInterruptionRequested():
                process.terminate()
                if not process.waitForFinished(500):
                    process.kill()
                    process.waitForFinished(-1)
                raise CleedError("Cancelled")
            process.waitForFinished(75)
            chunk = bytes(process.readAll()).decode("latin-1")
            self.messages = (self.messages + chunk)[-8192:]
            lines = (pending + chunk).split("\n")
            pending = lines.pop()[-8192:]
            energy = None
            for line in lines:
                if len(notices) < 100 and re.search(r"warning|error|\(lmax =", line, re.I):
                    notices[line.strip()] = None
                if match := re.search(r"=> E =\s*([0-9.]+) eV", line):
                    energy = match[1]
            if energy:
                self.progress.emit(f"Calculating intensities at {energy} eV…")
        tail = self.messages.partition("\n")[2] if len(self.messages) == 8192 else self.messages
        self.messages = "\n".join([*notices, "", "Solver output (last lines)", tail])
        if phase and os.path.dirname(phase) != phase:  # every path contains the top folder
            # The bytes were read as latin-1 above. The program writes them as UTF-8 or in a Windows code page.
            texts = {phase, *(phase.encode(code, "replace").decode("latin-1") for code in ("utf-8", "cp1252"))}
            names = "|".join(map(re.escape, texts))
            # Only the folder itself: not the end of a longer path, not the start of a longer name.
            self.messages = re.sub(rf"""(?<![\w.-])(?:{names})(?=$|[\s/\\"':,;)\]]|\.(?:\s|$))""", "CLEED_PHASE", self.messages)
        if process.exitStatus() != QProcess.ExitStatus.NormalExit or process.exitCode():
            raise CleedError(f"cleed_nsym stopped with status {process.exitCode()}")
        # The window presents the original messages instead of emitting Python warnings.
        return "", ""
