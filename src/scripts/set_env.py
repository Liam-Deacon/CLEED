#!/usr/bin/env python3
# encoding: utf-8

##############################################################################
# Author: Liam Deacon                                                        #
#                                                                            #
# Contact: https://github.com/Liam-Deacon/CLEED/issues                       #
#                                                                            #
# Created on 9 May 2014                                                      #
#                                                                            #
# Copyright: Copyright (C) 2014 Liam Deacon                                  #
#                                                                            #
# License: MIT License                                                       #
#                                                                            #
# Permission is hereby granted, free of charge, to any person obtaining a    #
# copy of this software and associated documentation files (the "Software"), #
# to deal in the Software without restriction, including without limitation  #
# the rights to use, copy, modify, merge, publish, distribute, sublicense,   #
# and/or sell copies of the Software, and to permit persons to whom the      #
# Software is furnished to do so, subject to the following conditions:       #
#                                                                            #
# The above copyright notice and this permission notice shall be included in #
# all copies or substantial portions of the Software.                        #
#                                                                            #
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR #
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,   #
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL    #
# THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING    #
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER        #
# DEALINGS IN THE SOFTWARE.                                                  #
#                                                                            #
##############################################################################
'''
set_env -- setup CLEED environment

set_env finds the values of the variables which CLEED needs, checks them, and saves them
in an INI file. Program paths are checked in the order: command line METAVAR > SYSTEM
PATH > CLEED_HOME.

A program cannot change the variables of the shell which starts it. Therefore the
commands for the shell go to the standard output, and all messages to the standard
error. In sh, bash and zsh:  eval "$(set_env.py)"
'''
import configparser
import os
import re
import shlex
import shutil
import sys
from argparse import ArgumentParser, RawDescriptionHelpFormatter

__version__ = '0.2'
__date__ = '2014-05-09'
__contact__ = 'https://github.com/Liam-Deacon/CLEED/issues'

WINDOWS = os.name == 'nt'
EXTENSIONS = ('aoi', 'sym', 'phsh')
SECTION = 'ENVIRONMENT'


def expand(value):
    '''Replace ~ and the variables of the system. Only for values of the command line and of INI
    files: the names of real folders may contain these signs, too.'''
    return os.path.expanduser(os.path.expandvars(value))


def which(program, home):
    '''Full path of a program from its path or name, or None'''
    if os.path.dirname(program):
        return shutil.which(os.path.abspath(program))
    found = shutil.which(program) or shutil.which(os.path.join(home, 'bin', program))
    return found and os.path.abspath(found)         # PATH may contain relative folders, too


def read_ini(filename):
    '''Variables of the section ENVIRONMENT, or without it of DEFAULT'''
    config = configparser.ConfigParser(interpolation=None)
    config.optionxform = str
    with open(filename) as ini:
        config.read_file(ini)
    return config, dict(config[SECTION] if config.has_section(SECTION) else config.defaults())


def write_ini(filename, config, variables):
    '''Write the variables to the section ENVIRONMENT, keep the other sections'''
    config[SECTION] = variables
    with open(filename, 'w') as ini:
        ini.write('; CLEED environment values set by: set_env.py\n')
        config.write(ini, space_around_delimiters=False)


def find_folders(variables):
    '''Set CLEED_HOME and CLEED_PHASE. This file is in the folder "bin" of CLEED.'''
    here = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
    home = os.path.abspath(variables.get('CLEED_HOME') or os.environ.get('CLEED_HOME') or here)
    phase = os.path.abspath(variables.get('CLEED_PHASE') or os.environ.get('CLEED_PHASE')
                            or os.path.join(home, 'phase'))
    for name, folder in (('CLEED_HOME', home), ('CLEED_PHASE', phase)):
        if not os.path.isdir(folder):
            raise ValueError("%s: there is no folder '%s'" % (name, folder))
        variables[name] = folder


def program_steps(args):
    '''Variables and programs, in the order in which the programs start each other'''
    leed = args.sym if 'sym' in args.ext else args.leed
    if 'aoi' in args.ext:
        steps = [('CSEARCH_LEED', args.aoi_leed), ('CAOI_LEED', leed),
                 ('CSEARCH_RFAC', args.aoi_rfac), ('CAOI_RFAC', args.rfac)]
    else:
        steps = [('CSEARCH_LEED', leed), ('CSEARCH_RFAC', args.rfac)]
    if 'phsh' in args.ext:
        steps[:1] = [('CSEARCH_LEED', args.phsh), ('PHASESHIFTS_LEED', steps[0][1])]
    return steps


def find_programs(steps, variables):
    '''Set the variables which have no value yet'''
    for name, program in steps:
        if name not in variables:
            variables[name] = which(program, variables['CLEED_HOME'])
            if not variables[name]:
                raise ValueError("the program '%s' is neither in PATH nor in '%s'"
                                 % (program, os.path.join(variables['CLEED_HOME'], 'bin')))


def check(steps, variables, search):
    '''Check all variables, and show the programs of a search'''
    files = [name for name in os.listdir(variables['CLEED_PHASE']) if name.endswith('.phs')]
    if not files:
        raise ValueError("CLEED_PHASE: there are no phase shifts (*.phs) in '%s'"
                         % variables['CLEED_PHASE'])
    message('phase shifts: %s (%i files)' % (variables['CLEED_PHASE'], len(files)))
    for name, program in [('search', search)] + [(name, variables[name]) for name, _ in steps]:
        found = which(program, variables['CLEED_HOME'])
        if not found:
            raise ValueError("%s: there is no program '%s'" % (name, program))
        message('%s: %s' % (name, found))


def message(text):
    '''The standard output is for the commands only'''
    print(text, file=sys.stderr)


def shell_command(name, value):
    '''Command which sets a variable'''
    if WINDOWS:
        return 'set "%s=%s"' % (name, value)
    return 'export %s=%s' % (name, shlex.quote(value))


class Parser(ArgumentParser):
    '''Writes the help and the version to the standard error too'''

    def _print_message(self, message, file=None):
        super()._print_message(message, sys.stderr)


def parse_arguments(argv):
    '''Command line options'''
    exe = '.exe' if WINDOWS else ''
    parser = Parser(
        prog='set_env.py', formatter_class=RawDescriptionHelpFormatter,
        description=__doc__ + '''
  Created by Liam Deacon on %s.
  Copyright 2014 Diamond Light Source Ltd. All rights reserved.

  Licensed under the Apache License 2.0
  http://www.apache.org/licenses/LICENSE-2.0

  Distributed on an "AS IS" basis without warranties
  or conditions of any kind, either express or implied.

  Please send your feedback, including bug notifications
  and fixes to: %s
''' % (__date__, __contact__))
    parser.add_argument('-c', '--check', action='store_true',
                        help='check all variables, and show the programs of a search')
    parser.add_argument('-x', '--ext', nargs='+', metavar='<ext>', action='append', default=[],
                        help="set enabled extensions; can be any of 'aoi', 'sym' or 'phsh'. Note: "
                        'Multiple extensions can be enabled simultaneously.')
    parser.add_argument('-e', '--env', nargs='+', metavar='<env>', action='append', default=[],
                        help='set custom environment values of the form: "<var>:<value>"')
    parser.add_argument('-i', '--input', metavar='<ini_file>', type=expand,
                        help='load custom environment from %(metavar)s.')
    parser.add_argument('-o', '--output', metavar='<ini_file>', type=expand,
                        help='save custom environment to %(metavar)s [default: "cleed.ini"]. '
                        'Note %(metavar)s is always written')
    programs = (('--aoi-leed', 'caoi_leed' + exe, 'angle of incidence LEED program wrapper'),
                ('--aoi-rfac', 'caoi_rfac' + exe, 'angle of incidence R-Factor wrapper program'),
                ('--leed', 'cleed_nsym' + exe, 'LEED program'),
                ('--search', 'csearch' + exe, 'search program, only for --check'),
                ('--sym', 'cleed_sym' + exe, 'symmetrised LEED program'),
                ('--rfac', 'crfac' + exe, 'R-Factor program'),
                ('--phsh', 'phsh.py', 'phase shifts program'))
    for option, default, text in programs:
        parser.add_argument(option, metavar='<%s>' % option.strip('-').upper().replace('-', '_'),
                            type=expand, help='path to %s [default: "%s"]' % (text, default))
    parser.add_argument('-v', '--verbose', action='store_true',
                        help='show the commands for the shell on the standard error, too')
    parser.add_argument('-V', '--version', action='version',
                        version='%%(prog)s - version %s' % __version__)
    args = parser.parse_args(argv)

    args.ext = [ext for group in args.ext for ext in group]
    for ext in args.ext:
        if ext not in EXTENSIONS:
            parser.error("unknown extension '%s' (possible: %s)" % (ext, ', '.join(EXTENSIONS)))
    custom = {}
    for env in [env for group in args.env for env in group]:
        name, colon, value = env.partition(':')
        if not colon:
            parser.error("'%s' is not of the form <var>:<value>" % env)
        custom[name] = expand(value)
    args.env = custom
    # options for programs have priority over the INI file
    args.new_programs = bool(args.ext)
    for option, default, _ in programs:
        name = option.strip('-').replace('-', '_')
        if getattr(args, name) is None:
            setattr(args, name, default)
        elif name != 'search':
            args.new_programs = True
    return args


def set_env(args):
    '''Find the values, check, print and save them. Returns the exit status'''
    config = configparser.ConfigParser(interpolation=None)
    config.optionxform = str
    variables = {}
    if args.input:
        config, variables = read_ini(args.input)
        for name in ('CLEED_HOME', 'CLEED_PHASE'):
            if name in variables and not os.path.isdir(variables[name]):
                variables[name] = expand(variables[name])
        if args.new_programs:
            for name in ('CSEARCH_LEED', 'CSEARCH_RFAC', 'CAOI_LEED', 'CAOI_RFAC', 'PHASESHIFTS_LEED'):
                variables.pop(name, None)
    variables.update(args.env)
    for name in variables:
        if not re.fullmatch('[A-Za-z_][A-Za-z0-9_]*', name):
            raise ValueError("'%s' is not the name of a variable" % name)
    find_folders(variables)
    steps = program_steps(args)
    find_programs(steps, variables)
    if args.check:
        check(steps, variables, args.search)
    for name, value in variables.items():
        command = shell_command(name, value)
        print(command)
        if args.verbose:
            message(command)
    output = os.path.abspath(args.output or 'cleed.ini')
    try:
        write_ini(output, config, variables)
    except (OSError, ValueError) as error:
        # The commands are printed anyway. It is only an error if the user asked for the file.
        message('set_env.py: %s' % error)
        return 1 if args.output else 0
    if args.verbose:
        message("Wrote environment to INI file '%s'" % output)
    return 0


def main(argv=None):
    '''Returns the exit status'''
    args = parse_arguments(argv)
    try:
        return set_env(args)
    except (OSError, ValueError, configparser.Error) as error:
        message('set_env.py: %s' % error)
        return 1


if __name__ == '__main__':
    sys.exit(main())
