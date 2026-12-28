from distutils.core import setup
import sys

import py2exe  # noqa: F401  (adds the command "py2exe" to setup)

sys.path.append("C:\\Program Files\\Microsoft Visual Studio 9.0\\VC\\redist\\x86\\Microsoft.VC90.CRT")
data_files = ""
setup(data_files=data_files, console=['set_env.py'])
