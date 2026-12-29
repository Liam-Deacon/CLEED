"""The R factor of arrays, without files and other programs.

This is the calculation of ``crfac`` from the library ``cleed_core``::

    from cleed import core

    result = core.r_factor([(experiment_10, theory_10), (experiment_01, theory_01)])
    print(result.value, result.shift)
"""

from __future__ import annotations

import ctypes
import ctypes.util
import os
import shutil
import sys
import warnings
from collections.abc import Iterable, Sequence
from functools import lru_cache
from pathlib import Path

import numpy as np

from .programs import CleedError, CleedWarning, RFactor, packaged_program

KINDS = {"rp": 1, "r1": 2, "r2": 3, "rb": 4, "rs": 5}

ABI = 1  #: CLEED_CORE_ABI of the structures below

_double_p = ctypes.POINTER(ctypes.c_double)


class _Curve(ctypes.Structure):
    _fields_ = [("n", ctypes.c_size_t), ("energy", _double_p), ("intensity", _double_p)]


class _Options(ctypes.Structure):
    _fields_ = [("type", ctypes.c_int), ("vi", ctypes.c_double), ("shift_first", ctypes.c_double),
                ("shift_last", ctypes.c_double), ("shift_step", ctypes.c_double)]


class _Pair(ctypes.Structure):
    _fields_ = [("experiment", ctypes.POINTER(_Curve)), ("theory", ctypes.POINTER(_Curve)), ("weight", ctypes.c_double)]


class _Result(ctypes.Structure):
    _fields_ = [("value", ctypes.c_double), ("error", ctypes.c_double), ("shift", ctypes.c_double),
                ("range", ctypes.c_double), ("curves", ctypes.c_size_t)]


def _candidates(folder: Path) -> list[Path]:
    """Where the library can be if the programs are in this folder: installed, or built."""
    if sys.platform == "win32":
        names = ["cleed_core.dll", "libcleed_core.dll"]
    else:
        names = ["libcleed_core.dylib" if sys.platform == "darwin" else "libcleed_core.so"]
    built = [parent / "src" / "cleed_core" for parent in (folder, *list(folder.parents)[:3])]
    folders = [folder, folder.parent / "lib", folder / "lib", *built]
    folders += [path / kind for path in built for kind in ("Release", "RelWithDebInfo", "MinSizeRel", "Debug")]
    return [path / name for path in folders for name in names]


def find_library() -> str:
    """Path of the library.

    It is searched beside the programs: in the folder ``CLEED_BIN`` (an environment variable, a build folder is possible
    too) or, if this is not set, in this package. Without a library in the package, it is searched in the folder of
    ``crfac`` in ``PATH``, and in the folder ``lib`` next to it. The last place are the folders of the system.
    ``CLEED_BIN`` can also be the path of the library itself.
    """
    folder = os.environ.get("CLEED_BIN")
    if folder:
        if Path(folder).is_file():
            return os.path.abspath(folder)
        for path in _candidates(Path(folder).absolute()):
            if path.is_file():
                return str(path)
        raise CleedError(f"the library cleed_core was not found in {folder} (CLEED_BIN)")
    program = packaged_program("crfac") or shutil.which("crfac")
    for path in _candidates(Path(program).resolve().parent) if program else []:
        if path.is_file():
            return str(path)
    installed = ctypes.util.find_library("cleed_core")
    if installed:
        return installed
    raise CleedError("the library cleed_core was not found: add the folder of crfac to PATH or set CLEED_BIN")


class _Place(ctypes.Structure):
    _fields_ = [("file", ctypes.c_char_p), ("base", ctypes.c_void_p), ("name", ctypes.c_char_p),
                ("address", ctypes.c_void_p)]


def _check_place(function: object, path: str) -> None:
    """On macOS, a library with the same name in DYLD_LIBRARY_PATH is loaded although ``path`` is complete."""
    if sys.platform == "darwin" and os.path.exists(path):
        place = _Place()
        ctypes.CDLL(None).dladdr(ctypes.cast(function, ctypes.c_void_p), ctypes.byref(place))
        if not place.file or not os.path.samefile(place.file, path):
            raise CleedError(f"macOS has loaded {os.fsdecode(place.file or b'another library')} instead of {path}. "
                             "Remove this folder from DYLD_LIBRARY_PATH")


@lru_cache(maxsize=None)
def _library(path: str) -> ctypes.CDLL:
    try:
        library = ctypes.CDLL(path)
        _check_place(library.cleed_core_abi, path)
        abi = library.cleed_core_abi()
    except (OSError, AttributeError) as error:
        raise CleedError(f"the library {path} cannot be used: {error}") from error
    if abi != ABI:
        raise CleedError(f"the library {path} does not fit to this version of the Python package (interface {abi}, not {ABI})")
    library.cleed_rfactor.argtypes = [ctypes.POINTER(_Pair), ctypes.c_size_t, ctypes.POINTER(_Options),
                                      ctypes.POINTER(_Result)]
    library.cleed_rfactor.restype = ctypes.c_int
    library.cleed_error_text.argtypes = [ctypes.c_int]
    library.cleed_error_text.restype = ctypes.c_char_p
    library.cleed_core_version.restype = ctypes.c_char_p
    return library


def version() -> str:
    """Version of the library."""
    return _library(find_library()).cleed_core_version().decode()


def _curve(points: Sequence, number: int, name: str) -> tuple[_Curve, np.ndarray]:
    try:
        data = np.array(points, dtype=float, order="C")  # a copy, so it is contiguous
    except ValueError as error:
        raise ValueError(f"the {name} of pair {number} is not (energies, intensities): {error}") from None
    if data.ndim != 2 or data.shape[0] != 2:
        raise ValueError(f"the {name} of pair {number} must be (energies, intensities), not an array of shape {data.shape}")
    energy, intensity = (row.ctypes.data_as(_double_p) for row in data)
    return _Curve(data.shape[1], energy, intensity), data


def r_factor(
    pairs: Iterable[Sequence],
    kind: str = "rp",
    vi: float = 4.0,
    shift: tuple[float, float, float] = (-10.0, 10.0, 0.5),
) -> RFactor:
    """Compare calculated with measured curves.

    :param pairs: for each beam ``(experiment, theory)`` or ``(experiment, theory, weight)``. A curve is
        ``(energies, intensities)`` with increasing energies in eV.
    :param kind: ``"rp"`` (Pendry), ``"r1"``, ``"r2"``, ``"rb"`` or ``"rs"``
    :param vi: imaginary part of the potential in eV
    :param shift: first and last shift of the theory, and the step, in eV
    :raises CleedError: if a curve is not usable or if there is nothing to compare

    Two or more zeros in a row at an end of an experiment mean "not measured". Nothing is compared in a gap of a curve, which
    is a step of more than ``2 vi`` and of more than three times the usual one. A :class:`~cleed.CleedWarning` tells if some
    of the pairs are not used, because they have no common energies or no structure.
    """
    if kind not in KINDS:
        raise ValueError(f"unknown R factor {kind!r}, possible are {', '.join(KINDS)}")
    library = _library(find_library())
    data, structures = [], []  # they must exist until the end of the call
    for number, (experiment, theory, *weight) in enumerate(pairs):
        curves = [_curve(experiment, number, "experiment"), _curve(theory, number, "theory")]
        data += curves
        structures.append(_Pair(*(ctypes.pointer(curve) for curve, _ in curves), *(weight or [1.0])))
    result = _Result()
    error = library.cleed_rfactor((_Pair * len(structures))(*structures), len(structures),
                                  _Options(KINDS[kind], vi, *shift), result)
    if error:
        raise CleedError(f"R factor: {library.cleed_error_text(error).decode()}")
    if result.curves < len(structures):
        missing = len(structures) - result.curves
        warnings.warn(f"{missing} of {len(structures)} pairs are not used for shift {result.shift:.1f} eV: "
                      "no common energies, or no structure", CleedWarning, stacklevel=2)
    return RFactor(result.value, result.error, result.shift, result.range)
