"""Python interface to the CLEED programs.

The calculations are done by the installed programs (cleed_nsym, crfac, csearch), this
package writes their input and reads their output::

    import cleed

    surface = cleed.InputFile.read("Ni111_Cu.inp")
    surface.move(0, z=6.19)
    curves = cleed.calculate(surface, "Ni111_Cu.bul")
    print(cleed.r_factor("Ni111_Cu.ctr", curves))
"""

from importlib.metadata import PackageNotFoundError, version

from .convergence import Convergence, converge
from .errors import ErrorBar, ErrorBars, NoMinimumError, error_bars
from .files import Atom, Curves, InputFile
from .mixtures import Mixture, combine, mix
from .programs import (
    CleedError,
    CleedWarning,
    Comparison,
    RFactor,
    SearchResult,
    calculate,
    compare,
    find_program,
    r_factor,
    search,
)
from .slabs import from_slab, to_slab
from .symmetry import Symmetry, find_symmetry

try:
    __version__ = version("cleed")
except PackageNotFoundError:  # used from the source code without installation
    __version__ = "unknown"

__all__ = [
    "Atom",
    "CleedError",
    "CleedWarning",
    "Comparison",
    "Convergence",
    "Curves",
    "ErrorBar",
    "ErrorBars",
    "InputFile",
    "Mixture",
    "NoMinimumError",
    "RFactor",
    "SearchResult",
    "Symmetry",
    "calculate",
    "combine",
    "compare",
    "converge",
    "error_bars",
    "find_program",
    "find_symmetry",
    "from_slab",
    "mix",
    "r_factor",
    "search",
    "to_slab",
]
