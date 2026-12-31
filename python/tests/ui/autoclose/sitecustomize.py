"""Let the real command cleed-gui close its window by itself, for .github/workflows/window.yaml."""
# With this folder in PYTHONPATH, Python imports this file at its start. The window closes after 3 seconds.
# The exit status is 3 if the window was not on the screen with the example. No option for users is needed.

from cleed.ui.window import Window
from PySide6.QtCore import QTimer
from PySide6.QtWidgets import QApplication

show = Window.show


def display(window):
    """Show the window and check it 3 seconds later."""
    show(window)

    def leave():
        platform = QApplication.platformName()
        shown = window.windowHandle().isExposed() and window.samples.rowCount() == 61
        print(f"cleed-gui: Qt platform {platform}, {window.width()} x {window.height()}, example shown: {shown}",
              flush=True)
        if shown and platform != "offscreen":
            window.close()
        else:
            QApplication.exit(3)

    QTimer.singleShot(3000, leave)


Window.show = display
