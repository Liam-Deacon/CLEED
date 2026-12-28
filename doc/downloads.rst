.. _downloads:

*********
Downloads
*********

Reference Manual (PDF)
======================

The canonical reference is the original manual:

* :download:`CLEED_Manual.pdf <CLEED_Manual.pdf>`

Programs
========

The command ``pip install`` for the programs is on the page :ref:`python_package`. The `releases
<https://github.com/Liam-Deacon/CLEED/releases>`_ have these files from version 0.2.0:

.. list-table::
   :header-rows: 1
   :widths: 34 66

   * - File
     - For
   * - :file:`cleed-*-linux-x86_64.tar.gz`, :file:`cleed-*-linux-aarch64.tar.gz`
     - Linux with glibc 2.35 or newer, for example Ubuntu 22.04, Debian 12 and Fedora 36
   * - :file:`cleed_*.deb`, :file:`cleed-*.rpm`
     - The same Linux systems, installed with ``sudo apt install ./cleed_*.deb`` or ``sudo dnf install ./cleed-*.rpm``. Examples, phase shifts and licences are in :file:`/usr/share/cleed`
   * - :file:`cleed-*-macos-arm64.tar.gz`, :file:`cleed-*-macos-x86_64.tar.gz`
     - macOS 11 or newer. If macOS refuses to start a program: ``xattr -dr com.apple.quarantine`` and the folder. The programs are not signed by Apple
   * - :file:`cleed-*-windows-x86_64.exe`, :file:`cleed-*-windows-x86_64.zip`
     - Windows 10 or newer, as an installer or as a folder
   * - :file:`cleed-*-webassembly.tar.gz`
     - Web pages, see :ref:`webassembly`

Unpack an archive where you like. It has the programs, the :ref:`library <library>`, some examples, and those phase
shifts whose origin is known: copper, nickel and an empty sphere. Compare your copy with the file :file:`SHA256SUMS` of
the release: ``sha256sum --check --ignore-missing SHA256SUMS`` (on macOS ``shasum -a 256``).

Source code
===========

The source is hosted on GitHub:

* Repository: https://github.com/Liam-Deacon/CLEED
* Releases: https://github.com/Liam-Deacon/CLEED/releases
