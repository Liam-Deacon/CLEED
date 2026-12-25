Chapter 18: Output files (SEARCH)
=================================

.. note::
   Text of the printed manual (``doc/CLEED_Manual.pdf``, pages 51-52), compared with the
   programs of December 2026. The complete list of the files is in :ref:`search_files`.

18.1 Log file
-------------

A protocol of the search is stored in the file ``<project>.log``, where ``<project>`` is
the name of the parameter input file up to the first dot. The log file starts with a list
of atom positions in the start geometry followed by a listing of the parameters and the
corresponding R factor values of each search step. The R factor ``rf``, the additional number ``rg`` for un-physical
geometries and their sum ``rt`` are listed separately. The search minimises the sum. If ``rg`` is greater than 1, there
is no LEED calculation (except for the first two geometries), and the line shows ``rfmax``, the largest R factor so
far, instead of ``rf``.

The end of the file contains the result. Look there first: a line which begins with ``=> The search has stopped at the
largest number of`` or with ``=> No useful result`` says that the result is perhaps not a minimum yet, or that there
is none. See :ref:`search_files`.

18.2 LEED files
---------------

The input parameter file for the LEED program is called ``<project>.par``. In order to
call the LEED program successfully, there must also exist a file called ``<project>.bul``
containing the bulk parameters, i.e. the geometrical and non-geometrical parameters which
are not varied within the structure search. The search program makes a copy ``<project>.bsr`` of it with the
angles of incidence of the search step, and the LEED program reads this copy. The calculated IV curves will be
stored in ``<project>.res``. ``<project>.out`` contains the control output from the LEED program.

The input parameter file, the bulk file and the calculated IV curves of the current best fit geometry are
copied to ``<project>.pmin``, ``<project>.bmin`` and ``<project>.rmin``, respectively. The best geometry is the one with
the smallest sum ``rt`` of R factor and penalty, among the calculated ones with a penalty ``rg`` up to 1.
If there is none, the search ends with an error. The files then contain one of the first two geometries which were calculated.
They are not written if no geometry was calculated, because ``theta`` was too large.

18.3 R factor files
-------------------

The output from the R factor program is written to the file ``<project>.dum``, which
contains only one line with the current R factor value, its relative error, the energy shift and the energy range,
see section 14.2 in :doc:`../part-3/ch14-rfactor-io`.

18.4 Vertex file
----------------

If the simplex method is used, the vertices of the simplex are stored in the file
``<project>.ver`` after each change of the simplex. The file ``<project>.vbk`` contains a
backup of the iteration step before. It does not exist after the first step. The option ``-v`` of the search program
continues a search from such a file.
