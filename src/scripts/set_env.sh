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
# The option --help shows the options. Only commands for the shell go to the standard
# output, all messages go to the standard error.

# With "source": start this file as a program, and run the commands which it prints.
if [ -n "${ZSH_VERSION:-}" ] || [ "${BASH_SOURCE:-$0}" != "$0" ]; then
    if _cleed_commands="$(sh "${BASH_SOURCE:-$0}" "$@")"; then
        eval "$_cleed_commands"
        [ -z "$_cleed_commands" ] || printf '%s\n' "$_cleed_commands"
        unset _cleed_commands
        return 0
    fi
    unset _cleed_commands
    return 1
fi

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
                  [--search <SEARCH>] [--phsh <PHSH>] [-V]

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
            found="$(cd "$(dirname "$1")" 2>/dev/null && pwd)/$(basename "$1")" ;;
        *)
            found="$(command -v "$1")"
            case $found in
                /*) ;;
                *) found="$CLEED_HOME/bin/$1" ;;
            esac ;;
    esac
    if [ ! -f "$found" ] || [ ! -x "$found" ]; then
        fail "the program '$1' is neither in PATH nor in '$CLEED_HOME/bin'"
    fi
    printf '%s\n' "$found"
}

# sets the variable $1 to the program $2, if there is no value from the command line
set_program()
{
    case " $names " in
        *" $1 "*) return ;;
    esac
    found="$(find_program "$2")" || exit 1
    export "$1=$found"
    names="$names $1"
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
                export "$name=$value"
                names="$names $name"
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
if [ -z "${CLEED_HOME:-}" ]; then
    file=$0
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
CLEED_PHASE="${CLEED_PHASE:-$CLEED_HOME/phase}"
folder="$(cd "$CLEED_PHASE" 2>/dev/null && pwd)" || fail "CLEED_PHASE: there is no folder '$CLEED_PHASE'"
CLEED_PHASE=$folder
names="CLEED_HOME CLEED_PHASE $names"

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
        eval "value=\$$name"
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
    eval "value=\$$name"
    printf "export %s='%s'\n" "$name" "$(printf '%s' "$value" | sed "s/'/'\\\\''/g")"
done
if [ -t 1 ]; then
    echo "set_env.sh: nothing is set, see --help. Use: source $0" >&2
fi
