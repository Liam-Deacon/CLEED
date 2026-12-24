.. _set_env:

set_env
=======

The programs of CLEED need :ref:`environment variables <environment>`: :envvar:`CLEED_PHASE` for the phase
shifts, and :envvar:`CSEARCH_LEED` and :envvar:`CSEARCH_RFAC` for a search. The scripts ``set_env`` in the folder
:file:`bin` of the installation find the values and set them.

A program cannot change the variables of the shell which starts it. Therefore the shell must read the script itself::

    source <folder of CLEED>/bin/set_env.sh            # bash, zsh

Put this line into the start file of your shell if the variables shall be there in each new window. It prints nothing
if all is well, because ``scp``, ``sftp`` and ``rsync`` fail if a start file prints something. The option ``--verbose``
shows the variables, and ``--check`` shows the programs.

In a script of your own, and in other shells (dash, ksh), use this instead::

    eval "$(<folder of CLEED>/bin/set_env.sh)"         # sh, dash, ksh, bash, zsh

In dash and ksh, ``. set_env.sh`` only prints a message.

The other scripts are:

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - Script
     - Use
   * - :file:`set_env.py`
     - The same options as :file:`set_env.sh`, and INI files (``-i``, ``-o``). Needs Python 3. It also prints the
       commands for the shell: ``eval "$(set_env.py)"``.
   * - :file:`set_env_csym.sh`, :file:`set_env_aoi.sh`, :file:`set_env_aoi_csym.sh`
     - Short forms of ``set_env.sh --ext sym``, ``--ext aoi`` and ``--ext aoi sym``. They are used in the same way,
       and take the same options.
   * - :file:`set_env.csh`
     - For csh and tcsh: ``source $CLEED_HOME/bin/set_env.csh``. No options. Set :envvar:`CLEED_HOME` before, the
       default is :file:`~/CLEED`.
   * - :file:`set_env.cmd`, :file:`set_env_csym.bat`, :file:`set_env_aoi.bat`, :file:`set_env_aoi_csym.bat`
     - For the command prompt of Windows: ``CALL C:\cleed\bin\set_env.cmd``. No options.

.. _set_env_syntax:

Syntax
------
::

    set_env.sh [-h] [-c] [-x <ext> [<ext> ...]] [-e <env> [<env> ...]]
               [--aoi-leed <AOI_LEED>] [--aoi-rfac <AOI_RFAC>] [--leed <LEED>]
               [--search <SEARCH>] [--sym <LEED_SYM>] [--rfac <RFAC>]
               [--phsh <PHSH>] [-v] [-V]

:file:`set_env.py` has the same options, and ``[-i <INI_FILE>] [-o <INI_FILE>]``.

The values are found in this way:

:envvar:`CLEED_HOME`
  The option ``-e``, then the variable if it is set already, then the folder above the script.

:envvar:`CLEED_PHASE`
  The option ``-e``, then the variable if it is set already, then the folder :file:`phase` in :envvar:`CLEED_HOME`.

Programs
  The option for the program, then :envvar:`PATH`, then the folder :file:`bin` in :envvar:`CLEED_HOME`. Old values
  of the variables are replaced.

If a folder or a program is not there, or an option is wrong, the scripts print a message on the standard error. The
exit status is not 0, and no variable is changed.

.. _set_env_options:

Options
^^^^^^^

:code:`-h`

:code:`--help`

  Show help message and exit.

:code:`-c`

:code:`--check`

  Check all variables, also those from ``-e``, and that there are phase shifts. Show the
  programs of a search, in the order in which they start each other.

:code:`-x <ext> [<ext> ...]`

:code:`--ext <ext> [<ext> ...]`

  Set enabled extensions, one or more of these:

  - ``sym``: use the symmetrised program ``cleed_sym``.
  - ``aoi``: several angles of incidence, see :ref:`caoi_leed`. Sets :envvar:`CAOI_LEED` and
    :envvar:`CAOI_RFAC`, too.
  - ``phsh``: calculate phase shifts in each step of the search, see :ref:`phsh`. Sets
    :envvar:`PHASESHIFTS_LEED`, too.

:code:`-e <env> [<env> ...]`

:code:`--env <env> [<env> ...]`

  Set custom environment values of the form: "<var>:<value>". A ``~`` at the start of the value is the home folder.
  :file:`set_env.py` also replaces variables like ``$HOME`` or ``%APPDATA%`` in the value.

:code:`-i <INI_FILE>`

:code:`--input <INI_FILE>`

  Load custom environment from the section ``[ENVIRONMENT]`` of :code:`<INI_FILE>`. Only
  :file:`set_env.py`. The options for programs and extensions have priority. In :envvar:`CLEED_HOME` and
  :envvar:`CLEED_PHASE`, ``~`` and variables are replaced if there is no folder with exactly this name.

:code:`-o <INI_FILE>`

:code:`--output <INI_FILE>`

  Save custom environment to :code:`<INI_FILE>` [default: "cleed.ini"].

  Only :file:`set_env.py`. Note that :code:`<INI_FILE>` is always written. If this is not possible, the script prints
  a message, and the commands for the shell all the same. The exit status is then 1 with the option ``-o``, and 0
  without it.

:code:`--aoi-leed <AOI_LEED>`

  Path to angle of incidence LEED wrapper program [default: "caoi_leed"].

:code:`--aoi-rfac <AOI_RFAC>`

  Path to angle of incidence R-Factor wrapper program [default: "caoi_rfac"].

:code:`--leed <LEED>`

  Path to LEED program [default: "cleed_nsym"].

:code:`--search <SEARCH>`

  Path to search program [default: "csearch"]. Only used by ``--check``.

:code:`--sym <LEED_SYM>`

  Path to symmetrised LEED program [default: "cleed_sym"].

:code:`--rfac <RFAC>`

  Path to R-Factor program [default: "crfac"].

:code:`--phsh <PHSH>`

  Path to phase shifts program [default: "phsh.py"].

:code:`-v`

:code:`--verbose`

  Show the commands for the shell on the standard error, too.

:code:`-V`

:code:`--version`

  Show program version information and exit.

.. _set_env_examples:

Examples
--------

::

    source set_env.sh --check


This will set the :envvar:`CLEED_HOME`, :envvar:`CLEED_PHASE`,
:envvar:`CSEARCH_LEED` (to 'cleed_nsym') and :envvar:`CSEARCH_RFAC` (to 'crfac')
environment variables and check to verify all paths are correct. The name alone is enough if
the folder is in :envvar:`PATH`.

::

    source set_env.sh --check --ext aoi sym phsh


In addition to the above example, this will set the :envvar:`CAOI_LEED`,
:envvar:`CAOI_RFAC` and :envvar:`PHASESHIFTS_LEED` environment variables.

::

    source set_env.sh --env CLEED_PHASE:"~/cleed/phase"


This will set the :envvar:`CLEED_PHASE` environment variable to the folder :file:`cleed/phase` in your
home folder.

::

    set_env.py -i env.ini --env CLEED_PHASE:"%APPDATA%/CLEED/phase" -o env.ini


This will load the environment from env.ini, then set the :envvar:`CLEED_PHASE`
environment variable to "%APPDATA%/CLEED/phase" before re-writing :file:`env.ini`
with the updated value.

.. _set_env_notes:

Notes
-----
In bash, ``source set_env.sh`` without options within a script of your own gets the arguments of that script, and so do
the short forms. This is a rule of bash. Use the form with ``eval`` there.

The folder :file:`src/scripts` of the source also contains :file:`set_env.pyx`, :file:`set_env.c` and
:file:`set_env2exe.py`. These are for an old version with Python 2 (``-DBUILD_SET_ENV=ON``), which does not compile
with Python 3. They are not needed any more, and are not installed.
