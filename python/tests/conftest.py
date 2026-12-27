"""The tests must not depend on the environment of the user, except for the folder of the programs."""

import os

for name in list(os.environ):
    if name.startswith(("CLEED_", "CSEARCH_", "CAOI_", "RF_HELP_FILE")) and name != "CLEED_BIN":
        del os.environ[name]
