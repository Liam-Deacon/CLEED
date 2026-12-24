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
import warnings
from collections.abc import Iterable, Sequence
from functools import lru_cache
from pathlib import Path

import numpy as np

from .programs import CleedError, CleedWarning, RFactor

KINDS = {"rp": 1, "r1": 2, "r2": 3, "rb": 4, "rs": 5}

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


def find_library() -> str:
    """Path of the library.

    It is searched in the folder ``CLEED_BIN`` (an environment variable, a build folder is possible too). If this is not
    set, it is searched beside the program ``crfac`` in ``PATH``, and then in the folders of the system.
    """
    names = ("libcleed_core.dylib", "libcleed_core.so", "cleed_core.dll", "libcleed_core.dll")
    folder = os.environ.get("CLEED_BIN")
    if folder:
        found = sorted(path for name in names for path in Path(folder).rglob(name))
        if not found:  # installed programs: bin/crfac, lib/libcleed_core.so
            found = [path for name in names for path in [Path(folder).parent / "lib" / name] if path.is_file()]
        if found:
            return os.path.abspath(found[0])
        raise CleedError(f"the library cleed_core was not found in {folder} (CLEED_BIN)")
    program = shutil.which("crfac")
    if program:
        binaries = Path(program).resolve().parent
        for path in [parent / name for parent in (binaries, binaries.parent / "lib") for name in names]:
            if path.is_file():
                return str(path)
    installed = ctypes.util.find_library("cleed_core")
    if installed:
        return installed
    raise CleedError("the library cleed_core was not found: add the folder of crfac to PATH or set CLEED_BIN")


@lru_cache(maxsize=None)
def _library(path: str) -> ctypes.CDLL:
    library = ctypes.CDLL(path)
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

    A :class:`~cleed.CleedWarning` tells if some of the pairs are not used, because they have no common energies or no
    structure.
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
