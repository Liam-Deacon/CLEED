#!/usr/bin/env bash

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

# Sets the variables which the programs of CLEED need. A program cannot change the
# variables of the shell which starts it. Therefore read this file into the shell:
#
#     source <folder of CLEED>/bin/set_env.sh             (bash, zsh)
#     eval "$(<folder of CLEED>/bin/set_env.sh)"          (sh, and in scripts)
#
# The option --help shows the options. The program prints commands for the shell on the
# standard output, and all messages on the standard error. With "source" nothing goes to
# the standard output: a start file of the shell must not print there (scp, rsync).

# ----- the same lines in set_env.sh and in its short forms -----
# Is this file read by the shell of the user ("source"), or is it started as a program?
_cleed_file=${BASH_SOURCE:-$0}
_cleed_source=""
if [ -n "${ZSH_VERSION:-}" ]; then
    eval '_cleed_file=${(%):-%x}'
    case ${ZSH_EVAL_CONTEXT:-file} in
        *file*) _cleed_source=yes ;;
    esac
elif [ -n "${BASH_VERSION:-}" ]; then
    ! (return 0 2>/dev/null) || _cleed_source=yes
else
    # other shells do not know the name of the file which they read
    grep -q '_cleed_source=no' "$0" 2>/dev/null || _cleed_source=no
fi
case $_cleed_source in
    yes)
        # start this file as a program, and run the commands which it prints
        if _cleed_commands="$(sh "$_cleed_file" "$@")"; then
            eval "$_cleed_commands"
            unset _cleed_file _cleed_source _cleed_commands
            return 0
        fi
        unset _cleed_file _cleed_source _cleed_commands
        return 1 ;;
    no)
        unset _cleed_file _cleed_source
        # shellcheck disable=SC2016  # the user shall read $( ), it is not a command of this file
        echo 'set_env: only bash and zsh can read this file. Use: eval "$(<folder of CLEED>/bin/<this file>)"' >&2
        return 1 ;;
esac
# ----- end of the same lines -----

__date__='2014-05-09'
__contact__='https://github.com/Liam-Deacon/CLEED/issues'

usage="Created by Liam Deacon on $__date__.
Copyright 2014 Diamond Light Source Ltd. All rights reserved.

Licensed under the Apache License 2.0
http://www.apache.org/licenses/LICENSE-2.0

Distributed on an \"AS IS\" basis without warranties
or conditions of any kind, either express or implied.

Please send your feedback, including bug notifications 
and fixes to: $__contact__

usage: source set_env.sh [-h] [-c] [-x <ext> [<ext> ...]] [-e <env> [<env> ...]]
                  [--leed <LEED>] [--sym <LEED_SYM>] [--rfac <RFAC>]
                  [--aoi-leed <AOI_LEED>] [--aoi-rfac <AOI_RFAC>]
                  [--search <SEARCH>] [--phsh <PHSH>] [-v] [-V]

Sets CLEED_HOME, CLEED_PHASE, CSEARCH_LEED and CSEARCH_RFAC. Programs are looked for
in the order: option > PATH > CLEED_HOME/bin.

  -h, --help            show this help message
  -c, --check           check all variables, and show the programs of a search
  -x, --ext <ext> ...   'sym' (symmetrised program), 'aoi' (several angles of
                        incidence, sets CAOI_LEED and CAOI_RFAC) or 'phsh' (phase
                        shifts in each step, sets PHASESHIFTS_LEED)
  -e, --env <env> ...   set other values: <var>:<value>
  --leed <LEED>         LEED program (default: cleed_nsym)
  --sym <LEED_SYM>      symmetrised LEED program (default: cleed_sym)
  --rfac <RFAC>         R factor program (default: crfac)
  --aoi-leed <AOI_LEED> LEED program for several angles (default: caoi_leed)
  --aoi-rfac <AOI_RFAC> R factor program for several angles (default: caoi_rfac)
  --search <SEARCH>     search program, only for --check (default: csearch)
  --phsh <PHSH>         program for phase shifts (default: phsh.py)
  -v, --verbose         show the commands for the shell on the standard error, too
  -V, --version         show the version
"

fail()
{
    echo "set_env.sh: $*" >&2
    exit 1
}

# prints the full path of the program $1
find_program()
{
    case $1 in
        */*)
            found=$1 ;;
        *)
            found="$(command -v "$1")"
            case $found in
                */*) ;;
                *) found="$CLEED_HOME/bin/$1" ;;
            esac ;;
    esac
    # (PATH may contain relative folders, too)
    folder="$(cd "${found%/*}/" 2>/dev/null && pwd)" || folder=/dev/null
    found="$folder/${found##*/}"
    if [ ! -f "$found" ] || [ ! -x "$found" ]; then
        fail "the program '$1' is neither in PATH nor in '$CLEED_HOME/bin'"
    fi
    printf '%s\n' "$found"
}

# The values are in variables with the prefix _cleed_env_ until they are printed. Otherwise
# --env could change variables of this script, or PATH.
set_value()
{
    eval "_cleed_env_$1=\$2"
    names="$names $1"
}

# sets the variable $1 to the program $2, if there is no value from the command line
set_program()
{
    case " $names " in
        *" $1 "*) return ;;
    esac
    found="$(find_program "$2")" || exit 1
    set_value "$1" "$found"
}

CDPATH=""                   # otherwise "cd" prints a text
leed=cleed_nsym
leed_sym=cleed_sym
rfac=crfac
aoi_leed=caoi_leed
aoi_rfac=caoi_rfac
search=csearch
phsh=phsh.py
extensions=""
names=""
check=0
verbose=0

while [ $# -gt 0 ]; do
    option=$1
    shift
    case $option in
        -h | --help)
            printf '%s' "$usage" >&2
            exit 0 ;;
        -V | --version)
            echo "set_env.sh version 0.2" >&2
            exit 0 ;;
        -c | --check)
            check=1
            continue ;;
        -v | --verbose)
            verbose=1
            continue ;;
        -x | --ext | -e | --env | --leed | --sym | --rfac | --aoi-leed | --aoi-rfac | --search | --phsh) ;;
        *)
            fail "unknown argument '$option', see --help" ;;
    esac
    case ${1:--} in
        -*) fail "the option $option needs a value" ;;
    esac
    case $option in
        -x | --ext)
            while [ $# -gt 0 ]; do
                case $1 in
                    -*) break ;;
                    aoi | sym | phsh) extensions="$extensions $1 " ;;
                    *) fail "unknown extension '$1' (possible: aoi, sym, phsh)" ;;
                esac
                shift
            done
            continue ;;
        -e | --env)
            while [ $# -gt 0 ]; do
                name="${1%%:*}"
                case $1 in
                    -*) break ;;
                    *:*) ;;
                    *) name="" ;;
                esac
                case $name in
                    "" | [!A-Za-z_]* | *[!A-Za-z0-9_]*) fail "'$1' is not of the form <var>:<value>" ;;
                esac
                value="${1#*:}"
                # shellcheck disable=SC2088
                case $value in
                    "~" | "~/"*) value="$HOME${value#"~"}" ;;
                esac
                set_value "$name" "$value"
                shift
            done
            continue ;;
        --leed) leed=$1 ;;
        --sym) leed_sym=$1 ;;
        --rfac) rfac=$1 ;;
        --aoi-leed) aoi_leed=$1 ;;
        --aoi-rfac) aoi_rfac=$1 ;;
        --search) search=$1 ;;
        --phsh) phsh=$1 ;;
    esac
    shift
done

# folders: this file is in the folder "bin" of CLEED, perhaps with a link to it
CLEED_HOME="${_cleed_env_CLEED_HOME:-${CLEED_HOME:-}}"
if [ -z "$CLEED_HOME" ]; then
    file=$_cleed_file
    while [ -L "$file" ]; do
        link="$(readlink "$file")"
        case $link in
            /*) file=$link ;;
            *) file="$(dirname "$file")/$link" ;;
        esac
    done
    CLEED_HOME="$(cd "$(dirname "$file")/.." && pwd)"
fi
folder="$(cd "$CLEED_HOME" 2>/dev/null && pwd)" || fail "CLEED_HOME: there is no folder '$CLEED_HOME'"
CLEED_HOME=$folder
CLEED_PHASE="${_cleed_env_CLEED_PHASE:-${CLEED_PHASE:-$CLEED_HOME/phase}}"
folder="$(cd "$CLEED_PHASE" 2>/dev/null && pwd)" || fail "CLEED_PHASE: there is no folder '$CLEED_PHASE'"
CLEED_PHASE=$folder
custom=$names
names=""
set_value CLEED_HOME "$CLEED_HOME"
set_value CLEED_PHASE "$CLEED_PHASE"
names="$names $custom"

# programs, in the order in which they start each other
steps="CSEARCH_LEED"
case $extensions in
    *" sym "*) leed=$leed_sym ;;
esac
case $extensions in
    *" phsh "*)
        set_program CSEARCH_LEED "$phsh"
        steps="$steps PHASESHIFTS_LEED"
        first=PHASESHIFTS_LEED ;;
    *)
        first=CSEARCH_LEED ;;
esac
case $extensions in
    *" aoi "*)
        set_program $first "$aoi_leed"
        set_program CAOI_LEED "$leed"
        set_program CAOI_RFAC "$rfac"
        set_program CSEARCH_RFAC "$aoi_rfac"
        steps="$steps CAOI_LEED CSEARCH_RFAC CAOI_RFAC" ;;
    *)
        set_program $first "$leed"
        set_program CSEARCH_RFAC "$rfac"
        steps="$steps CSEARCH_RFAC" ;;
esac

if [ $check = 1 ]; then
    set -- "$CLEED_PHASE"/*.phs
    [ -f "$1" ] || fail "CLEED_PHASE: there are no phase shifts (*.phs) in '$CLEED_PHASE'"
    echo "phase shifts: $CLEED_PHASE ($# files)" >&2
    found="$(find_program "$search")" || exit 1
    echo "search: $found" >&2
    for name in $steps; do
        eval "value=\$_cleed_env_$name"
        found="$(find_program "$value")" || fail "$name is not correct"
        echo "$name: $found" >&2
    done
fi

printed=" "
for name in $names; do
    case $printed in
        *" $name "*) continue ;;
    esac
    printed="$printed$name "
    eval "value=\$_cleed_env_$name"
    command="export $name='$(printf '%s' "$value" | sed "s/'/'\\\\''/g")'"
    printf '%s\n' "$command"
    [ $verbose = 0 ] || printf '%s\n' "$command" >&2
done
if [ -t 1 ]; then
    echo "set_env.sh: nothing is set, these are only the commands. See --help" >&2
fi
