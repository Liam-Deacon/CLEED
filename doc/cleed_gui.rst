.. _cleed_gui:

****************
The CLEED window
****************

Use :command:`cleed-gui` to inspect a surface and calculate its diffraction curves.
A beam is a spot in the diffraction pattern. Its two indices (h, k) identify it.
An I(V) curve shows how its intensity changes with the energy of the incident
electrons. An intensity of 1 is the intensity of the incident beam.

Install from source
===================

Follow :ref:`python_package` for the compilers and virtual environment. CLEED is
not yet on PyPI. In the top folder of the source code, use Python 3.10 to 3.15
on a system with PySide6 Essentials 6.12 wheels.

.. code-block:: console

   $ python3 -m pip install ".[ui]"
   $ cleed-gui

The optional extra installs Qt for Python. The usual Python package still
works without Qt, including on Python 3.9. **Licences** shows where to find
the licence texts for the window and the libraries it uses.

GitHub tests each change of the window on Linux, macOS and Windows with
Python 3.12. On Linux the window needs a desktop session.
The window needs about 800 × 650 pixels of free screen, counted after the
scaling of the system, so 1920 × 1080 at 150 % is large enough.

Try two copper heights
======================

1. The window opens with a **simulated example**. A copper atom sits 1.90 Å
   above the outermost layer of a square nickel surface. Select a row in
   the site table. The ring marks that site in both views. Two sites can
   lie on top of one another when viewed from above.

2. The dashed curve is a simulated reference for the same structure with
   the copper at 2.10 Å. Select **Run** to calculate the 1.90 Å curve
   with :command:`cleed_nsym`. The solid line shows the new result.
   Compare the peaks for beam (0, 0) between 50 and 170 eV. Only that beam
   has a saved reference. Both curves are simulations. The inputs are
   invented for this example. The copper file lacks the highest phase
   shift (order 9) at each energy. The solver reports this and uses zero
   for it. This example uses orders only up to 6. Check convergence for
   your own structure.

   .. figure:: _static/figures/cleed_window.png
      :alt: Top and side views of copper on nickel and the two simulated intensity curves for beam (0, 0).

      Changing the height changes the intensity of the reflected beam.

3. Choose another beam with the arrow keys. **Export CSV** saves the
   displayed samples, with one row per series and energy. **Save PNG**
   saves the graph and structure. Both ask before replacing a file.
   Use Tab to move between controls, Space to press a button and the
   arrow keys to read the tables.

Open your files
===============

Select **Open** and choose a surface (:file:`*.inp`) or the bulk underneath
(:file:`*.bul`). Confirm the other file or cancel the second dialog to
inspect one file alone. The views show the listed positions in angstrom,
without repeating the cell. To see a calculation you already have, open a
:file:`*.res` file on its own.

Check the two filenames, program and phase shift folder before you run.
See :ref:`python_which_programs` for the program selection. The package has
only ``Ni_BVH``, ``Cu_BVH`` and ``Null``. For other atoms set
:envvar:`CLEED_PHASE` before starting. Clear overrides to use the packaged
simulation. Reopen files after editing them. The calculation uses the
copy read when you opened them.

**Cancel** stops the program which calculates. Closing the window stops it too.
If you replaced it with a script of your own which starts other programs,
these may go on.
After a cancellation or error the previous curves remain. Read the
messages below the tables for warnings and the end of the solver output.

This window uses separate surface and bulk files. It cannot fit measurements,
read control files, calculate an R factor or show the diffraction pattern.
The old program in :file:`src/cleed-gui` is a separate application.
