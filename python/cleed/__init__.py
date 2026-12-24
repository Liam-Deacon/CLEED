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

from .files import Atom, Curves, InputFile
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

try:
    __version__ = version("cleed")
except PackageNotFoundError:  # used from the source code without installation
    __version__ = "unknown"

__all__ = [
    "Atom",
    "CleedError",
    "CleedWarning",
    "Comparison",
    "Curves",
    "InputFile",
    "RFactor",
    "SearchResult",
    "calculate",
    "compare",
    "find_program",
    "from_slab",
    "r_factor",
    "search",
    "to_slab",
]
