:orphan:

Which coordinates still differ between starts?
==============================================

A fit from several starts can end at structures with nearly the same R factor. This example shows which atoms differ.
It takes all ends within one Pendry rise of the best R factor. For each coordinate it prints the largest distance from
the best fit. A large distance means that these curves alone do not fix the coordinate, or that a start got stuck.

An invented example::

   $ python examples/start_spread.py --span 800 fit.json
   Solver example/1 | No alignment | Best fit.json#1 R=0.1, limit=0.12 (vi=4 eV, span=800 eV)
   inside fit.json#2 R=0.119
   Atom        Axis   Largest difference (Å)   Start           At a bound
   0 X         x      0.04                     fit.json#2      start
   The difference is below 0.02 Å in 5 of 6 coordinates.

Use results of the full calculation only. Save each ``fit(...).to_record()`` as JSON. Match beam overlaps across files.
For ``--span``, sum the overlaps of theory and experiment in eV across beams. ``cleed errors`` prints this as ``dE``.
Only ``rp`` fits with coordinates in Å can be compared. In Python, pass an xy matrix, shift in Å and
zero-based order of like atoms to ``spread(files, span, operations=[(matrix, shift, order)])``. Identity always counts.
These endpoints give no confidence interval or proof of a global minimum. Use ``cleed errors`` for error bars.
