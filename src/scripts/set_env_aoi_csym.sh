#! /bin/bash
# Sets the variables for several angles of incidence, with symmetry (bash, zsh):
#     source set_env_aoi_csym.sh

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

# this file may be a link to the one in the folder "bin" of CLEED
file=$_cleed_file
while [ -L "$file" ]; do
    link="$(readlink "$file")"
    case $link in
        /*) file=$link ;;
        *) file="$(dirname "$file")/$link" ;;
    esac
done
exec sh "$(dirname "$file")/set_env.sh" --ext aoi sym "$@"
