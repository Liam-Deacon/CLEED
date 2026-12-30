"""The two projections and the selected beam, also used for PNG export."""

from PySide6.QtCore import QPointF, QRectF, Qt
from PySide6.QtGui import QColor, QPainter, QPen, QPolygonF
from PySide6.QtWidgets import QWidget

CENTER = Qt.AlignmentFlag.AlignCenter


class Plot(QWidget):
    """Draw input coordinates in angstrom and intensity against energy in eV."""

    def __init__(self):
        super().__init__()
        self.setAccessibleName("Structure and intensity. Values are in the tables below.")
        self.setMinimumSize(740, 290)
        self.sites, self.series, self.selected = [], [], -1
        self.title = ""

    def paintEvent(self, event):
        """Redraw from the input coordinates and original samples, in logical pixels."""
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        bg = self.palette().base().color()
        p.fillRect(self.rect(), bg)
        ink = self.palette().text().color()
        dark = bg.lightness() < 128
        blue = QColor("#56d7ef" if dark else "#006888")
        orange = QColor("#ffb973" if dark else "#ad4900")
        grid = self.palette().mid().color()
        grid.setAlpha(115)
        w, h = self.width(), self.height()
        split = w // 3 if self.sites else 0
        p.setPen(ink)
        p.drawText(14, 22, p.fontMetrics().elidedText(self.title, Qt.TextElideMode.ElideMiddle, w - 28))
        if self.sites:
            atoms = [atom for _, atom in self.sites]
            ranges = [(min(v), max(v)) for v in zip(*[(a.x, a.y, a.z) for a in atoms])]
            (left, right), (bottom, top), (low, high) = ranges
            half = (h - 32) / 2
            scale = min((split - 54) / max(1, right - left), (half - 58) / max(1, high - low, top - bottom))
            for offset, label, axis, centre in [(30, "Top   x →   y ↑", "y", (top + bottom) / 2),
                                                (30 + half, "Side   x →   z ↑", "z", (high + low) / 2)]:
                p.setPen(ink)
                p.drawText(QRectF(0, offset, split, 24), CENTER, label + "    (Å)")
                mid = offset + half / 2 + 12
                p.setPen(grid)
                p.drawRect(QRectF(14, offset + 26, split - 28, half - 30))
                for i in sorted(range(len(atoms)), key=lambda i: i == self.selected):
                    point = QPointF(split / 2 + (atoms[i].x - (left + right) / 2) * scale,
                                    mid - (getattr(atoms[i], axis) - centre) * scale)
                    p.setPen(QPen(blue, 2))
                    p.setBrush(blue if self.sites[i][0] == "Surface" else bg)
                    p.drawEllipse(point, 7, 7)
                    p.setBrush(Qt.BrushStyle.NoBrush)
                    if i == self.selected:
                        p.setPen(QPen(orange, 2))
                        p.drawEllipse(point, 11, 11)
        area = QRectF(split, 32, w - split, h - 32)
        if not self.series:
            p.setPen(ink)
            p.drawText(area, CENTER, "Run a surface and bulk pair or open a .res file to see curves.")
            return
        x0, x1 = split + 86, w - 40
        y0, y1 = h - 52, 80
        start = min(x[0] for _, x, y in self.series)
        end = max(x[-1] for _, x, y in self.series)
        peak = max(y.max() for _, x, y in self.series) or 1
        p.setPen(ink)
        p.drawText(x0, 68, "Intensity  (incident beam = 1)")
        p.drawText(QRectF(x0, h - 25, x1 - x0, 22), CENTER, "Energy  (eV)")
        for i in range(5):
            x = x0 + (x1 - x0) * i / 4
            y = y0 + (y1 - y0) * i / 4
            p.setPen(grid)
            p.drawLine(QPointF(x, y0), QPointF(x, y1))
            p.drawLine(QPointF(x0, y), QPointF(x1, y))
            p.setPen(ink)
            p.drawText(QRectF(x - 40, y0 + 4, 80, 22), CENTER, f"{start + (end - start) * i / 4:.5g}")
            p.drawText(QRectF(split, y - 11, 84, 22), CENTER, f"{peak * i / 4:.3g}")
        for i, (name, energy, intensity) in enumerate(self.series):
            reference = name.startswith("Simulated reference")
            style = Qt.PenStyle.DashLine if reference else Qt.PenStyle.SolidLine
            p.setPen(QPen(orange if reference else blue, 2, style))
            x = split + 18 + i * (w - split) // 2
            p.drawLine(x, 39, x + 28, 39)
            p.drawText(x + 36, 44, name)
            p.drawPolyline(QPolygonF([QPointF(x0 + (e - start) / (end - start) * (x1 - x0),
                                              y0 + value / peak * (y1 - y0))
                                      for e, value in zip(energy, intensity)]))
