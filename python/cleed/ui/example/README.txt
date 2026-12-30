Simulated copper on a square nickel surface
===========================================

These invented inputs and the simulated reference are GPL-3.0-or-later.
They illustrate a change in height. They are not a converged model or a
measurement. Ni_BVH and Cu_BVH come from CLEED (data/phase/ORIGINS.txt).

To reproduce demo.res with cleed_nsym 0.2.0 (revision 42e823e3edc0),
run this in the example folder using the CLEED Python package and those
phase shifts. The window calculates demo.inp unchanged at 1.90 angstrom.

    import cleed

    surface = cleed.InputFile.read("demo.inp")
    surface.move(0, z=2.10)
    curves = cleed.calculate(surface, "demo.bul")
    cleed.Curves(curves.energy, [(0, 0)], curves[0, 0][:, None]).write("demo.res")
