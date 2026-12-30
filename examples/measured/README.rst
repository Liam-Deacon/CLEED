CLEED against measured curves
*****************************

Five surfaces with measured I(V) curves and reference structures. The results are explained on the page "Compared with
measurements" of the documentation. The rules, and each change of them, are in ``PROTOCOL.rst``. ``DATA_SETS.rst`` lists
all measured curves which we found, with their licences.

Calculate again
===============

With the Python package of CLEED (``pip install .`` in the main folder)::

    python run.py                 three surfaces
    python run.py ni111-o         both nickel references, the ideal surface, the fit and the wrong structure
    python run.py --all           also ir100-o and fe2o3, which are slow
    python run.py --errors ag100  with error bars
    python run.py --fit ag100     one search from the ideal surface
    python run.py --searches tite2   R factors of the results from all starts, also for ir100-o

On a busy computer the three surfaces took 6 minutes. ``ir100-o`` alone took 17 minutes, and its error bars 50 minutes more.

Files
=====

Each folder has these files:

=====================  ==============================================================================================
``curves.csv``         Measured curves, energy in eV and one column for each beam. Not for nickel, see below.
``surface.ctr``        Which calculated beam belongs to which column, with the weights of the domains.
``surface.bul``        Bulk and settings.
``published.inp``      Original reference. For nickel we assumed one height, see below.
``raised.inp``         Nickel only. The same model with O and the first nickel layer 0.037 angstrom higher.
``start.inp``          Ideal surface, the start of the search. For silver this is the published structure.
``fitted.inp``         Structure with the lowest R factor of all searches. ``PROTOCOL.rst`` has the starts.
``searches``           Results of the searches from all starts, only for ``tite2`` and ``ir100-o``.
``wrong.inp``          A structure which is wrong on purpose.
``search.txt``         Parameters of the search. ``run.py`` adds these lines to the start structure.
``*.phs``              Phase shifts, made from ``phase.bul`` and ``phase.inp``.
=====================  ==============================================================================================

The phase shifts are made with ``phaseshifts`` 1.0.1, in a new folder inside of the folder of the case::

    phsh -b ../phase.bul -s ../phase.inp -f cleed -l 12 -r 20 800 5

``phsh`` needs the programs of A. Barbieri and M. A. Van Hove, which are not a part of ``phaseshifts``. The command
``phaseshifts fetch-bvh`` shows their terms, fetches and compiles them. It is needed only once.

The first line of the phase shift files was changed, because it contained the name of the user and the time.

Where the curves are from
=========================

The curves are the work of the named authors. Please cite them if you use the curves. The full notices of the licences
are in ``LICENCES.rst``, keep this file together with the curves. We changed only the format: other names of the beams,
empty lines removed, five digits. Those of iron oxide end at 366 eV here. The authors have processed their curves
before, and ``crfac`` smooths them again.

ag100
    L. Hammer, unpublished, in the `documentation of ViPErLEED
    <https://www.viperleed.org/stable/content/calc/examples.html>`__, `CC BY 4.0
    <https://creativecommons.org/licenses/by/4.0/>`__. The published structure is that of Li et al., another
    measurement, https://doi.org/10.1103/PhysRevB.43.7305.
ir100-o
    The same documentation, CC BY 4.0. Structure and vibrations: A. M. Imre, M. Riva, F. Kraushofer, M. Schmid,
    https://doi.org/10.48436/xsptw-81983, CC BY 4.0. Article about the surface: Ferstl et al.,
    https://doi.org/10.1103/PhysRevB.93.235406.
tite2
    A. Raabgrund, T. Kißlinger, A. Wegerich, L. Hammer, M. A. Schneider, https://doi.org/10.5281/zenodo.19706033, CC BY
    4.0, copyright of the authors. Article: https://doi.org/10.1103/xydg-j877.
fe2o3
    F. Kraushofer, A. M. Imre, G. Franceschi, T. Kißlinger, E. Rheinfrank, M. Schmid, U. Diebold, L. Hammer, M. Riva,
    https://doi.org/10.48436/hgg42-xss85, CC BY 4.0. Article: https://doi.org/10.1103/PhysRevResearch.7.013005.
ni111-o
    Not copied. ``run.py`` reads them from ``examples/models/nio``, an example which is in CLEED since its first public
    version. The files say how they were made: recorded in April 2001, two to six curves averaged, then smoothed
    (``nio_0101.smo2`` twice over three points, the other nine with a Fourier filter, and ``nio_1212.fsm`` also once over
    three points). We do not know who measured them. We could not read Braun and Held,
    https://doi.org/10.1016/j.susc.2005.07.024, to check if they used these curves.

    Both references use rounded numbers from abstracts. Neither is the exact published structure.
    We used the thesis abstract (https://doi.org/10.14288/1.0061777) and assumed bulk spacing for the three Ni atoms
    bonded to O. This puts the fourth Ni atom 1.913 angstrom above layer 2 in ``published.inp``. After the comparison
    we added ``raised.inp`` with 1.95 angstrom from the article abstract of Vu Grimsby et al.,
    https://doi.org/10.1016/0039-6028(90)90586-W. The search started from ``start.inp``.
