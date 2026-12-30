[![FOSSA Status](https://app.fossa.com/api/projects/git%2Bgithub.com%2FLiam-Deacon%2FCLEED.svg?type=shield)](https://app.fossa.com/projects/git%2Bgithub.com%2FLiam-Deacon%2FCLEED?ref=badge_shield)
[![Run the first notebook on Binder](https://mybinder.org/badge_logo.svg)](https://mybinder.org/v2/gh/Liam-Deacon/CLEED/HEAD?labpath=examples%2Fnotebooks%2F1_first_surface.ipynb)

CLEED package
=============

Introduction
------------

CLEED helps surface scientists test where atoms sit. It compares measured low-energy electron diffraction (LEED) curves with a full calculation for each trial structure. You can compare sites far apart.
The same free C code runs in a terminal, from Python and in web pages. Choose ViPErLEED for symmetry, domains and error analysis, or cleedpy for an overlayer in Python with YAML input.

[Why CLEED?](https://liam-deacon.github.io/CLEED/why_cleed.html) explains what to install and when to use two programs together.
See also the [original manual](https://github.com/Liam-Deacon/CLEED/blob/master/doc/CLEED_Manual.pdf) and the [issue tracker](https://github.com/Liam-Deacon/CLEED/issues).

Installation
------------

The [Python package](https://liam-deacon.github.io/CLEED/python_package.html) is not yet on PyPI.
To install it from source, you need Git and compilers for C and C++.

    python3 -m pip install git+https://github.com/Liam-Deacon/CLEED.git

The package includes the programs except `mkiv`. It omits most phase shifts. For the [desktop window](doc/cleed_gui.rst) and its simulated example, run `python3 -m pip install ".[ui]"` in the source folder, then `cleed-gui`.

For an installation with everything, CLEED needs a C compiler, CMake (3.21 or newer) and libtiff:

| System | Command |
| --- | --- |
| Debian, Ubuntu | `sudo apt-get install build-essential cmake libtiff-dev` |
| macOS (Homebrew) | `brew install cmake libtiff` |
| Windows | Visual Studio with the C++ tools, and [vcpkg](https://learn.microsoft.com/vcpkg/) |

Compile the programs, test them, and install them into a folder of your choice:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DWITH_PHASESHIFTS=OFF -DINSTALL_DOC=OFF -DBUILD_TESTING=ON
    cmake --build build --config Release --parallel
    ctest --test-dir build -C Release
    cmake --install build --config Release --prefix ~/cleed

On Windows, add `-DCMAKE_TOOLCHAIN_FILE=<folder of vcpkg>/scripts/buildsystems/vcpkg.cmake` to the
first command. CMake then installs libtiff itself.

The programs are in `~/cleed/bin`, the phase shifts in `~/cleed/phase` and the examples in
`~/cleed/examples`. The programs need to know where the phase shifts are, and `csearch` which
programs it should use:

    export PATH="$HOME/cleed/bin:$PATH"
    export CLEED_PHASE="$HOME/cleed/phase"
    export CSEARCH_LEED="$HOME/cleed/bin/cleed_nsym"
    export CSEARCH_RFAC="$HOME/cleed/bin/crfac"

In the PowerShell of Windows:

    $env:PATH = "$HOME\cleed\bin;$env:PATH"
    $env:CLEED_PHASE = "$HOME\cleed\phase"
    $env:CSEARCH_LEED = "$HOME\cleed\bin\cleed_nsym.exe"
    $env:CSEARCH_RFAC = "$HOME\cleed\bin\crfac.exe"

CLEED also runs in web pages and in Node, see
[WebAssembly](https://liam-deacon.github.io/CLEED/webassembly.html).

Getting Started
---------------

New to LEED? The documentation has a [first structure determination, step by
step](https://liam-deacon.github.io/CLEED/start_here.html) and
[Jupyter notebooks](https://liam-deacon.github.io/CLEED/notebooks.html).

`cleed_nsym` calculates any surface. `cleed_sym` uses rotation axes and mirror planes and is
faster for symmetric surfaces at normal incidence. The tests compare both programs.

**Did you use an older version of CLEED?** Corrections to CLEED in December 2026 changed intensities and
R factors. [This page](https://liam-deacon.github.io/CLEED/corrections.html) shows which input is
concerned, how much, and what to calculate again.

A set of sample input files for Er/Si(111) (no expt. IV curves), Benzene on Ru(0001)
and O and Cu/Ni(111) can be found in under SIER, RUBENZ, NIO and NICU in the 'examples/'
directory of the CLEED installation.

There are three files for each search (in addition to phase shifts and experimental data)
which have to be created by the user:

<bul_file> *.bul
Bulk geometry and non-geometric parameters

<inp_file> *.inp
Specifies start geometry for the search and search parameters (symmetry etc.)

<ctr_file> *.ctr
Specifies correspondence between theoretical and experimental IV curves.

A detailed description of the file format can be found in 'doc/CLEED_Manual.pdf', but it is
probably easiest to use one of the sample input files and modify it.
All other files are created by the programs.
The search can be monitored through the `*.log` file; at each point of the search the
current best fit geometries and IV curves can be found in `*.rmin` and `*.pmin`.

These files are all described in the CLEED manual.

The phase shift input must have the same format as for the VanHove/Tong programs with a
first line added that contains the number of energies and lmax.  For each type of atoms
there must be a separate file in the directory 'phase/' called `<atom>.phs`. The directory
is passed to the LEED program through the environment variable CLEED_PHASE.

Before starting any program 3 environment variables have to be set:

CLEED_PHASE (see above)
CSEARCH_LEED (path to executable LEED-IV program: normally cleed_nsym)
CSEARCH_RFAC (path to executable R factor program: crfac)

The script 'bin/set_env.sh' in the folder of the installation does this. The shell must read it:

    source <folder of CLEED>/bin/set_env.sh

The option --help shows how to choose other programs. See also 'doc/LEED_programs/set_env.rst'.

The search is started by:

    csearch -i <inp_file>

'csearch' is a master program that calls the LEED-IV program (cleed_nsym) and the
R factor program (crfac) to calculate IV curves and R factors for a given trial
structure and optimises the geometry parameters of the surface geometry in order to
minimise the R factor using the simplex method (other search methods are currently tested).

The LEED-IV program can be called outside the search by

    cleed_nsym -i <par_file> -b <bul_file> -o <res_file> > <out_file>

<par_file> is usually created by the search program. It contains only the
positions of the overlayer atoms that are optimised during the search. An example is
given in 'examples/NIO'. The LEED-IV program produces a lot of control output (written
to stdout). Therefore it is best to redirect stdout to a file using the '>' command.
It is best to check the LEED-IV program separately first, after you have made any
alterations to the input file.

In order to test the R factor program separately, call it by:

    crfac -c <ctr_file> -t <output_file_from_cleed>

On Linux machines, for the search it is recommended to use the 'nohup' command together
with '&' which runs the search in the background:

    nohup csearch -i <inp_file> > <out_file> 2> <err_file> &

In the NiO111_2x2O example each iteration takes about 90-100s (2.4 GHz Linux PC), the
final R factor after convergence should be around 0.1322 and it takes around 183
iteration to get there from the start geometry specified in Ni111_2x2O.inp
(see attached *.log file).

The example in NICU leads to an R factor of 0.068 after 39 iterations (about one second
per iteration).

All information necessary to restart the search at the current position is stored in
*.ver. If the search stops for any reason, e.g. because it has reached the limit
of iterations (currently 2000), it can be restarted by:

    nohup csearch -i <inp_file> -v <ver_file> 1> <out_file> 2> <err_file> &

GOOD LUCK

Georg Held

License
-------

See `LICENSE.txt`. License and dependency scan status: [FOSSA](https://app.fossa.com/projects/git%2Bgithub.com%2FLiam-Deacon%2FCLEED).
