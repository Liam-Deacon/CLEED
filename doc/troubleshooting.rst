.. _troubleshooting:

***************
Troubleshooting
***************

Common issues and quick checks when running CLEED.

Missing phase shift files
=========================

Symptoms: errors about missing ``*.phs`` or no phase shift directory.

- Ensure ``CLEED_PHASE`` points to a directory containing element ``.phs`` files.
- Regenerate phase shifts with ``phsh`` and verify output names. See :ref:`phsh` for setup.

Input file prefix mismatch
==========================

Symptoms: tools cannot find matching inputs or generate output files with
unexpected names.

- Use the same prefix for ``.bul``, ``.inp``, and ``.ctr`` files (for example,
  ``Ni111_2x2O``).

R-factor fails to find theoretical beams
========================================

Symptoms: ``crfac`` reports missing theoretical indices.

- Verify that your ``.ctr`` mappings match the beam list in the ``.res`` file.
- Check that the calculated energy range overlaps the experimental data.

Results differ from those of an older version
---------------------------------------------

Symptoms: the same input gives other intensities or another R factor than before.

- This is expected after the corrections of December 2026. :ref:`corrections` shows which input is concerned and how
  large the changes are.
- The line ``#rv`` in the result file shows which version of the source was used (:ref:`file_versions`).

Unexpected parameter defaults
=============================

Symptoms: runs succeed but results look wrong or ignore expected settings.

- Parameters can appear in any order. Write each one only once: which of two lines is used
  depends on the parameter.
- If a parameter is missing, CLEED may fall back to an internal default.

.. _unknown_keyword:

Unknown keyword, or an atom is not used
=======================================

Symptoms::

    * warning (check_input_files): unknown keyword in the file "Ni111.inp", the line is not used: pp: Cu_BVH 0. 0. 6.09
    * warning (check_input_files): an atom "pb:" in the file "Ni111.inp" of the overlayer is not used: pb: Cu_BVH 0. 0. 6.09

The line is probably a typing error (here ``pp:`` for ``po:``), or it is in the wrong file. The calculation goes on
without it: an atom is missing, or a parameter has its default value. Only if no atom is left, the program stops. Correct the file and calculate again. Write ``#`` in front
of comments. See :ref:`keyword_files` for all keywords and their files.

latt stops with an error
========================

Symptoms: ``*** error (latt): ...`` with options or files which former versions accepted.

- "unknown option": write the full name of the option, as in :ref:`latt_options`. The value is a separate
  argument: ``-a 3.52``, not ``-a3.52``.
- "wrong values ... in line": a number is missing, or has a comma instead of a point. Former versions
  ignored such a line, so an atom was missing in the result.
- "no unit cell found": use a larger value for ``-d``.
- "too many atoms": use smaller values for ``nl:`` or ``il:``. The limit is 10\ :sup:`9`, for the number of cells
  times the number of atoms in a cell.
- "does not start with the symbol of an element": write ``-n Ni``, not ``-n Nickel``. Other programs do not know
  such atoms.

If a script reads the vectors ``b1``, ``b2`` and ``b3`` from the standard output of :code:`latt`: they are now on the standard
error. Use ``-o`` and read :file:`<file>.inf`, or write ``2>&1`` behind the command.

mkiv stops with an error
========================

Symptoms: ``*** error (mkiv): ...`` and the exit status 1, also with input files which former
versions accepted.

- "wrong arguments in line": the name in this line of :file:`mkiv.inp` or :file:`mkiv.var` is not
  known. Former versions printed this message and went on with the default.
- "more spots than NDESIRE": count the lines with spots. Former versions ignored the line after
  the last spot.
- "there is no mask": write ``H_CENTER``, ``V_CENTER`` and ``ROUTER`` into the
  input file, or give the name of a mask.
- "is not a grey image": convert the image to grey, without a colour table, 8 or 16 bit.
- "do not give two basis vectors": choose reference spots which are not in one line, and not close
  to each other.
- "cannot be ... at the same time": two files have the same name, for example the mask and the image
  with the marked spots (:file:`ima.byte`). Give one of them another name.
- "is larger than the image": a value of ``RANGE``, ``RANGE_MIN``, ``SCALE_A``, ``SCALE_B``, ``SCALE_MIN`` or
  ``VERH`` in :file:`mkiv.var` is too large.

All intensities of mkiv have a wrong factor
===========================================

Symptoms: ``***warning: no beam current (-b or SMOOTH), 100 is used for all images``.

- TIFF images do not contain the beam current. Give it with ``-b``. If the current was the same
  for all images, only a common factor of all intensities is wrong.
