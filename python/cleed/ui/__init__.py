"""Optional desktop window. Importing this module does not need Qt."""

import os
import sys


def main() -> int:
    """Start the window and return the process exit status."""
    try:
        if sys.version_info < (3, 10):
            raise ModuleNotFoundError(name="PySide6")
        from PySide6 import QtWidgets

        from .window import Window
    except ModuleNotFoundError as error:
        if error.name != "PySide6":
            raise
        print('To open the CLEED window, run python -m pip install ".[ui]" in the CLEED source folder '
              'with Python 3.10 to 3.15.', file=sys.stderr)
        return 2
    screens = ("DISPLAY", "WAYLAND_DISPLAY", "WAYLAND_SOCKET", "QT_QPA_PLATFORM")
    if sys.platform == "linux" and not any(os.environ.get(name) for name in screens):
        print('The CLEED window needs a display, and this session has none. Start it in a desktop session, '
              'or connect with "ssh -X".', file=sys.stderr)
        return 2  # Qt would abort
    app = QtWidgets.QApplication([sys.argv[0]])
    window = Window()
    window.show()
    return app.exec()
