'''
The log file of cleed-gui. This module does not need Qt.

@author: Liam Deacon

@copyright: 2014 Liam Deacon

@license: GNU General Public License 3.0

'''

from __future__ import print_function

import logging
import logging.handlers
import os
import platform
import sys


def log_folder(app, system=None, environ=None, home=None):
    '''Return the folder of the user for the log files of app.

    Windows: %LOCALAPPDATA%\\app\\Logs, macOS: ~/Library/Logs/app,
    others: $XDG_STATE_HOME/app/log, which is ~/.local/state/app/log by default.
    The arguments are for tests.
    '''
    system = system or platform.system()
    environ = os.environ if environ is None else environ
    home = home or os.path.expanduser('~')
    if system == 'Windows':
        base = environ.get('LOCALAPPDATA') or os.path.join(home, 'AppData', 'Local')
        return os.path.join(base, app, 'Logs')
    if system == 'Darwin':
        return os.path.join(home, 'Library', 'Logs', app)
    base = environ.get('XDG_STATE_HOME', '')
    if not os.path.isabs(base):  # not set, or not valid
        base = os.path.join(home, '.local', 'state')
    return os.path.join(base, app, 'log')


def file_handler(app, folder=None):
    '''Return a handler which writes app.log, and at most one older file, app.log.1.

    The folder is created if it is missing. If the file cannot be written, there is a
    message on stderr, and the program goes on without a log file.
    '''
    try:
        folder = folder or log_folder(app)
        if not os.path.isdir(folder):
            os.makedirs(folder)
        return logging.handlers.RotatingFileHandler(
            os.path.join(folder, app + '.log'), maxBytes=1000000, backupCount=1, encoding='utf-8')
    except (IOError, OSError) as error:
        print('*** warning (%s): no log file is written: %s' % (app, error), file=sys.stderr)
        return logging.NullHandler()
