.. _phsh:

phsh
====

:code:`phsh` is a Python based program used to quickly and easily
generate the :file:`*.phs` files necessary for calculating the LEED-IV 
curves using :ref:`cleed`.

CLEED does not contain or build this package. With Python 3.9 or newer, install version 1.0.1 or newer and check
the executable and its version::

    python --version
    python -m pip install "phaseshifts>=1.0.1"
    python -c "import shutil; print(shutil.which('phsh'))"
    phsh --version

Make sure ``phsh`` is the executable from the Python environment where you installed the package. If your shell still
finds an older command, check its path and refresh the shell's command cache. See :ref:`correction_phsh` and the
`phaseshifts guide <https://phaseshifts.readthedocs.io>`_.

For the Barbieri and Van Hove backend, install a Fortran compiler and run ``phaseshifts fetch-bvh`` once. It shows
the authors' terms and asks before fetching, correcting, compiling and testing the programs. Follow the phaseshifts
guide for this setup and for other backends. Run ``phsh --help`` for the available options.

.. _phsh_syntax:

Syntax
------
::
  
    phsh [-h] -b <bulk_file> -s <slab_file> [-t <temp_dir>] [-l <lmax>]
            [-f <format>] [-S <subdir>] [-v] [-V]

  
.. _phsh_options:
  
Options
^^^^^^^

:code:`-h`

:code:`--help`
  Show help message and exit.

:code:`-b <bulk_file>` 

:code:`--bulk <bulk_file>`
  Path to MTZ bulk or CLEED :file:`*.bul` input file.
  
:code:`-s <slab_file>`

:code:`--slab <slab_file>`
  Path to MTZ slab or CLEED :file:`*.inp` input file.
  
:code:`-g`

:code:`--generate-only`
  Generate phase shifts, but do not launch :envvar:`PHASESHIFTS_LEED` 
  sub-process.
    
:code:`-t <temp_dir>`

:code:`--tmpdir <temp_dir>`
  Temporary directory for intermediate file generation.
  
:code:`-l <lmax>`

:code:`--lmax <lmax>`
  Maximum angular momentum quantum number [default=10].
  
:code:`-f <format>`

:code:`--format <format>`
  Use specific phase shift format i.e. 'CLEED' [default=None].
  
:code:`-S <subdir>`

:code:`--store <subdir>`
  Directory for phase shift output in formats other than CLEED. Intermediate files use ``--tmpdir``.
  
:code:`-v`

:code:`--verbose`
  Set verbosity level [default: None].
  
:code:`-V`

:code:`--version`
  Show program's version information and exit.

.. _phsh_compatibility:
  
CLEED compatibility
-------------------
Generate the phase shift files before running a geometry search. Do not point :envvar:`CSEARCH_LEED` directly at
``phsh``: CLEED passes a search parameter file with ``-i``, which phaseshifts version 1 treats as structured input.
An adapter for generating phase shifts during a search has not been validated here.
  
.. _phsh_notes:
  
Notes
-----
Copyright 2013-2014 Liam Deacon. All rights reserved.

Licensed under the MIT license (see LICENSE file included in the 
`phaseshifts <https://pypi.python.org/pypi/phaseshifts>`_ package for details)

Please send your feedback, including bugs notifications
and fixes, to: https://github.com/Liam-Deacon/CLEED/issues
