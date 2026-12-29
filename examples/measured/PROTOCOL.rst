Rules for the comparison with measured curves
=============================================

Written on 28th December 2026, before the first R factor of these cases was calculated. The R factors of the authors
were known. A later change is not made in this text, it is in the list at the end with its reason.

Data
----

* All beams which the authors published, with the energies at which they compared them. No beam is left out later.
* The curves are used as published. They are not smoothed again by hand.
* Data without a licence which allows it are not in this folder.

Structure
---------

* "Published" is the best structure of the authors, or that of the named article if the curves have no structure.
* The fit starts from the ideal surface (bulk positions, an adsorbate at the start height of the authors), not from
  the published structure.
* Nothing is fitted which is not in the table of the fitted coordinates.

Calculation
-----------

=================================  ===================================================================================
Imaginary potential                The value of the authors, constant. 4.5 eV if there is none.
Real potential                     Constant, ``vr: -10``. One shift of the energy scale is fitted for all beams.
Vibrations                         From the files of the data set, isotropic. They are not fitted.
Angle                              Normal incidence. Angles below 1 degree in the files are effective values for a
                                   beam which is not parallel.
Domains                            The fractions of the authors.
Phase shifts                       ``phaseshifts`` 1.0.1 with its defaults (relativistic, exchange 0.72), 20 to 800 eV
                                   in steps of 5 eV. Each kind of place has its own table.
Muffin-tin radii                   The covalent radii of the package. If spheres overlap, all radii of the case are
                                   multiplied by one factor, so that the nearest pair touches.
Highest l (``lm``)                 The lowest l for which all phase shifts of l + 1 are below 0.01 rad at the highest
                                   energy inside the crystal.
Beams (``ep``)                     1e-4.
Energies                           Steps of 3 eV, or 4 eV if the curves end below 350 eV.
=================================  ===================================================================================

R factor
--------

* Pendry's R factor from ``crfac`` with ``-v`` equal to the imaginary potential, shifts from -15 to 15 eV in steps of
  0.25 eV. ``crfac`` smooths both curves with this width.
* The same without smoothing by us from a second program, because that is the number which most authors give.
* A wrong structure is calculated too. If its R factor is not clearly higher, the case shows nothing.
* Up to 0.20 is called good, up to 0.30 usable, and more than that not reproduced.

Fit
---

* ``csearch`` with its default method. The error of a coordinate is the change which raises the R factor from R to
  R (1 + RR), all others kept, with RR = sqrt(8 V / range).
* A coordinate agrees if the difference is at most the root of the sum of both squared errors. If the authors give
  no error, 0.03 angstrom is used for them.

If a case misses
----------------

These calculations may be used to look for the reason. They do not replace the result in the table: a potential which
depends on the energy, the effective angle, other vibrations, other radii, one more l, a smaller ``ep``.

Later changes
-------------

* 28th December 2026, before the first R factor: the Barbieri and Van Hove programs behind ``phaseshifts`` give l up
  to 12. At 700 eV the phase shifts of silver and iridium with l = 12 are still 0.1 rad, at 510 eV those of tellurium
  0.13 rad, so the rule for the highest l cannot be kept there. These cases use ``lm: 12`` for all energies. The
  range of the energies stays that of the authors. The R factor is also given for the energies up to 350 eV, where
  l = 12 is enough or nearly enough.
* 28th December 2026, after the first run, an error in the input files: the amplitudes in the files of the authors are
  those of the movement in three dimensions, ``dr1`` of CLEED. They were written as ``dr3 a a a``, which is too large
  by the square root of 3. It was found because the calculated curves were compared with those which the authors
  calculated, not because of the R factors. The definition is in their article (reference 52 of
  10.1103/PhysRevResearch.7.013005), and a Debye temperature of 420 K gives 0.043 angstrom for iridium at 100 K, the
  number in their file, only for three dimensions. R factors of the published structures with the error: Ir(100)-O
  0.147 (0.229 without smoothing), TiTe2 0.247 (0.307). Silver and Ni(111)-O were not affected.
* 28th December 2026, before the first R factor of iron oxide: its layers are thick, so one energy takes 5 seconds and
  the time grows with the third power of the number of partial waves. This case ends at 350 eV with ``lm: 10``, which
  fulfils the rule for l, and steps of 4 eV. The third layer has the positions of the bulk, from which the authors found
  differences up to 0.015 angstrom in height. There is no fit, only the R factors of the published and of the ideal
  structure.
* 28th December 2026, before the first fit of iridium: this fit uses the energies up to 350 eV, because one
  calculation up to 700 eV takes over a minute. For this range the rules above give ``lm: 11`` and steps of 4 eV. The R
  factor of the result is calculated for all energies.
* 28th December 2026, after the first run: the vibrations of Ni(111)-O are from a file of 2001. CLEED counted these
  numbers twice until December 2026, and its page about corrections says that such values must be multiplied by the
  square root of 2 now. This was forgotten. The R factor of the published structure was 0.305 before (0.329 without
  smoothing) and is 0.293 (0.317) now.
* 28th December 2026, after the first R factor of iron oxide: the crystal was not perpendicular to the beam in this
  measurement. The documentation of ViPErLEED says so, and the authors fitted an angle of 0.8939 degrees in the
  direction y. The rule above took this for an effective value, which was wrong for this case. The direction in the files of
  CLEED (``ip: 90``) was found by a comparison with the calculated curves of the authors, not with the measured ones.
  With normal incidence the R factor of the published structure was 0.205 (0.322 without smoothing).
* 28th December 2026, after the fit of Ni(111)-O: the sideways shift of nickel is compared without its sign. The search
  went to the other side than the published structure (0.024 against 0.07 angstrom). The measured curves are the mean
  of two mirror domains, so both sides are the same structure. This was checked: R is 0.0779 for +0.024 and for -0.024.
  With the sign the difference would be 0.094 angstrom and would not agree within the error bars (0.080).
* 28th December 2026, after a review: the rule "Nothing is fitted which is not in the table of the fitted coordinates"
  was not kept. The searches fitted 24 coordinates, and the table had 15. The other nine were three distances of TiTe2,
  four coordinates of Ni(111)-O and two distances of Ir(100)-O. One of them misses: the distance of Ti to Te in the third
  layer of TiTe2 is 1.913 angstrom, and the authors have 1.658. The searches were not repeated. The table has all 24
  now, and a test compares it with the parameters of the search. For the third layer of TiTe2 the authors give errors of
  the heights (table IV of 10.1103/xydg-j877), so the errors of both atoms were combined.
* 28th December 2026, after the same review: only the sideways shift of nickel is compared without its sign. The script had
  left out the sign of all coordinates, which could have hidden a wrong sign. No result changed.
* 29th December 2026, after all results were published: the height of the first nickel layer in the published structure of
  Ni(111)-O was our assumption. The summary of the thesis, which we had used, does not give it. The summary of the article
  (10.1016/0039-6028(90)90586-W) has 1.95 angstrom from the nickel atom without O to the second layer, and
  ``published.inp`` has 1.913. The page said that the summary of the article does not give this distance. That was wrong,
  we had not read it. ``raised.inp`` has O and the first nickel layer 0.037 angstrom higher, and all else is the same. R is
  0.216 and not 0.293 (0.223 and not 0.317 without smoothing). The shift of the energy is 2.25 eV and not 0.75. The
  tables keep 0.293, which is the planned comparison. We knew the results before this change. The search started from the
  ideal surface and does not change.
* 29th December 2026, after the same check: the 0.12 angstrom of the summary of the thesis can be the difference of the
  heights of both kinds of nickel atoms, as in our files, or the movement from the height in the bulk. With 1.95 angstrom
  the difference is about 0.20 in the second case. The result of the search, 0.094, agrees only with the first one. This
  is open. The table of the coordinates keeps 0.120.
* 28th December 2026, calculations after the same review, which do not replace a result in the tables. All R factors are
  those of ``crfac``, and the limit is R (1 + RR).

  - Where R really reaches the limit, the other coordinates fixed: first distance of silver -0.007 and +0.009 (parabola
    0.009), and with the second distance fitted again -0.007 and +0.010. First distance of TiTe2 -0.021 and +0.018
    (parabola 0.020). Last distance of Ti to Te in TiTe2 -0.101 and +0.143 (parabola 0.095). Sideways shift of nickel: all
    values from -0.072 to +0.072 are below the limit.
  - The published structure of TiTe2 has R 0.1515, and the limit of the structure which was found is 0.1534. So the
    curves do not decide between both, although one distance differs by 0.255 angstrom. Our own error bars with
    the other coordinates fixed do not show this. This says nothing about the error bars of the authors.
  - TiTe2 with the third layer and the third gap as published, and all distances above as found: R is 0.1364. The search
    ended at 0.1376, so it stopped before the best structure.

Second search of TiTe2
----------------------

Written on 28th December 2026, before the first of these runs. The first search of TiTe2 ended at R 0.1376 with 1.913
angstrom for the last distance of Ti to Te. The authors have 1.658, and with their third layer R was 0.1364. So this plan
was made with the knowledge that the first search had stopped too early.

* Nine starts. The last distance of Ti to Te and the third gap are changed against the bulk crystal (1.708 and 3.082
  angstrom), not against the published structure. All other distances start as in the bulk crystal, so the layers above
  move with the change.

  =====  ====================  ==================
  Start  Last Ti to Te         Third gap
  =====  ====================  ==================
  0      0 (the first search)  0
  1      -0.3                  0
  2      +0.3                  0
  3      0                     -0.3
  4      0                     +0.3
  5      -0.2                  -0.2
  6      -0.2                  +0.2
  7      +0.2                  -0.2
  8      +0.2                  +0.2
  =====  ====================  ==================

* All settings are those of the first search: nine heights, the simplex method, first steps of 0.1 angstrom, vibrations,
  potential, energies and beams. The search ends when the best and the worst corner of the simplex agree to 5e-4, the
  default of ``csearch``, in all runs.
* Each search is started once more from its own result with a new simplex. This shows if it had stopped too early.
* No start is left out, also if it fails or ends far away.
* The report has for each start: R after the first and after the second run, the last distance of Ti to Te, the third gap,
  and the number of calculations. Two results are the same minimum if all nine distances agree within 0.02 angstrom.
* The limit is R (1 + RR) of the lowest R of all runs. All minima below this limit are reported.
* The structure with the lowest R becomes the result of the table. Its error bars are calculated as before. The first
  result stays in this file.
* The page says one of these: the first search stopped too early, if there is one minimum within the limit. These curves do
  not fix this distance, if there are minima within the limit which are different in it. The difference from the
  published value stays, if the lowest minimum has it.

The searches of Ag(100), Ni(111)-O and Ir(100)-O are started once more from their own results with a new simplex and the
same settings. If R falls by more than 0.001, this surface gets at least six starts too, with changes of up to 0.3
angstrom in the two coordinates with the largest error bars. Iron oxide had no search.

Result of these runs, 28th December 2026. Ti to Te and the third gap are those after the second run, in angstrom:

  =====  =========  =========  =========  =========  =========  =========  ============
  Start  Change of  Change of  R, first   R, second  Ti to Te   Third gap  Calculations
         Ti to Te   third gap  run        run
  =====  =========  =========  =========  =========  =========  =========  ============
  0      0          0          0.1376     0.1363     1.940      2.988      188 + 95
  1      -0.3       0          0.1392     0.1363     1.315      3.041      192 + 112
  2      +0.3       0          0.1410     0.1372     2.280      2.970      199 + 108
  3      0          -0.3       0.1380     0.1368     1.633      2.697      259 + 99
  4      0          +0.3       0.1373     0.1360     1.944      3.292      189 + 98
  5      -0.2       -0.2       0.1387     0.1380     1.608      2.930      197 + 88
  6      -0.2       +0.2       0.1369     0.1363     1.609      3.323      162 + 90
  7      +0.2       -0.2       0.1373     0.1364     1.947      2.980      193 + 87
  8      +0.2       +0.2       0.1362     0.1362     1.952      3.379      295 + 89
  =====  =========  =========  =========  =========  =========  =========  ============

* The nine structures are in ``tite2/searches``, and those of iridium in ``ir100-o/searches``. ``run.py --searches``
  calculates their R factors again. The R factors of the first runs are from the files of the searches, which are not here.
* The lowest R is 0.1360, start 4. The limit is 0.1516, and all nine results are below it. No run failed. Starts 0 and
  7 found the same minimum, so there are eight.
* **In our fit these curves do not fix the last distance of Ti to Te.** This is judged by the limit above, and it holds for
  these settings: nine heights, fixed vibrations, our phase shifts, all 16 beams, ``crfac``. It does not say that the
  published structure or its error bars are wrong. The results reach from 1.315 to 2.280 angstrom, and their
  R factors differ by 0.0020. In our fit they do not fix the third gap (2.697 to 3.379) and the third distance of Te to Ti (1.708
  to 2.033) either.
* The six distances above them differ by at most 0.007 angstrom between the nine results.
* The published distance, 1.658 angstrom, is inside of this range. A result near it, 1.609 angstrom, has R 0.1363.
* The first run stopped too early: the second one lowered R in 8 of 9 cases, by up to 0.0038. But this was not the
  reason for the distance of 1.913 angstrom, as the page said before. After the second run it was 1.940.
* Where R of the new structure really reaches the limit, the other distances fixed: first distance -0.018 and +0.019
  angstrom (parabola 0.019), last distance of Ti to Te -0.100 and +0.123 (parabola 0.088).

Restart of the other searches: silver has R 0.0563 before and 0.0563 after, nickel 0.0779 before and 0.0779 after.
Iridium has 0.1128 before and 0.1098 after, see the next section.

Second search of Ir(100)-O
--------------------------

Written on 28th December 2026, after the restart of iridium and before the first of these runs. With a new simplex R fell
from 0.1128 to 0.1098 (up to 350 eV, as in the search). This is more than 0.001, so the first search had stopped too
early here too.

* The two coordinates with the largest error bars are the distance of the two Ir atoms below O (0.027 angstrom) and the
  height of O above Ir (0.020 angstrom). Six more starts change them against ``start.inp`` (2.712 and 1.150 angstrom). The
  other coordinates start as in the bulk crystal.

  =====  =============  ===========
  Start  Ir-Ir below O  O above Ir
  =====  =============  ===========
  1      -0.3           0
  2      +0.3           0
  3      0              -0.3
  4      0              +0.3
  5      -0.2           +0.2
  6      +0.2           -0.2
  =====  =============  ===========

* Start 0 is the first search and its restart.
* Settings, end of the search, one restart for each start, limit and report are those of TiTe2 above. The limit uses R and
  the energy range of the search, up to 350 eV.

Result of these runs, 28th December 2026. The distances are those after the second run, in angstrom, and R is that of
the search, up to 350 eV:

  =====  =========  =========  =========  =========  =========  =========  ============
  Start  Change of  Change of  R, first   R, second  Ir-Ir      O above    Calculations
         Ir-Ir      O          run        run        below O    Ir
  =====  =========  =========  =========  =========  =========  =========  ============
  0      0          0          0.1128     0.1098     2.851      1.290      104 + 96
  1      -0.3       0          0.1098     0.1096     2.855      1.285      183 + 81
  2      +0.3       0          0.1115     0.1100     2.855      1.287      87 + 76
  3      0          -0.3       0.3700     0.3683     2.835      0.857      90 + 74
  4      0          +0.3       0.1102     0.1097     2.851      1.287      158 + 79
  5      -0.2       +0.2       0.1099     0.1099     2.852      1.286      256 + 74
  6      +0.2       -0.2       0.3700     0.3686     2.830      0.857      90 + 65
  =====  =========  =========  =========  =========  =========  =========  ============

* The lowest R is 0.1096, start 1. The limit is 0.1238. No run failed.
* Five results are below the limit. All six coordinates agree in them within 0.006 angstrom, so this is one minimum.
* Starts 3 and 6 had the oxygen atom 0.2 or 0.3 angstrom lower. They ended in another minimum, with O at 0.857
  angstrom and R 0.3683 or more. This is far above the limit, so the curves exclude it.
* For all energies this structure has R 0.094, and the first one had 0.096.
* The first search had stopped too early, by 0.0032 in R. The largest change of a coordinate is 0.014 angstrom.
