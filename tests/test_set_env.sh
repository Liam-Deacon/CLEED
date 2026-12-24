#!/bin/sh
# The scripts which set the variables of CLEED, in a folder like that of an installation
# and with an empty environment.
#
# usage: sh test_set_env.sh <src/scripts> <working folder> [<python3>]
scripts=$1
work=$2
python=$3
failed=0

rm -rf "$work"
mkdir -p "$work/cleed it's/bin" "$work/cleed it's/phase" "$work/other/bin" "$work/home/cleed/phase" "$work/run" || exit 1
work=$(cd "$work" && pwd -P)
top="$work/cleed it's"                          # a blank and a quotation mark in the name
cp "$scripts"/set_env* "$top/bin/" || exit 1
for program in cleed_nsym cleed_sym caoi_leed caoi_rfac crfac csearch phsh.py; do
    printf '#!/bin/sh\necho %s\n' "$program" > "$top/bin/$program"
done
printf '#!/bin/sh\n' > "$work/other/bin/cleed_nsym"
chmod +x "$top"/bin/* "$work/other/bin/cleed_nsym"
echo > "$top/phase/Ni.phs"
cd "$work/run" || exit 1

fail()
{
    echo "FAILED: $*" >&2
    failed=1
}

# with <search path> <command>...: a program with no other variables than these
with()
{
    search=$1
    shift
    env -i HOME="$work/home" PATH="$search" TERM=dumb "$@"
}

# expect <name> <expected lines> <real lines>
expect()
{
    if [ "$2" != "$3" ]; then
        fail "$1
--- expected
$2
--- is
$3"
    fi
}

system=/usr/bin:/bin
show='for name in CLEED_HOME CLEED_PHASE CSEARCH_LEED PHASESHIFTS_LEED CAOI_LEED CSEARCH_RFAC CAOI_RFAC; do
    printenv $name | sed "s|^|$name=|"; done'
folders="CLEED_HOME=$top
CLEED_PHASE=$top/phase"
default="$folders
CSEARCH_LEED=$top/bin/cleed_nsym
CSEARCH_RFAC=$top/bin/crfac"
symmetry="$folders
CSEARCH_LEED=$top/bin/cleed_sym
CSEARCH_RFAC=$top/bin/crfac"
angles="$folders
CSEARCH_LEED=$top/bin/caoi_leed
CAOI_LEED=$top/bin/cleed_nsym
CSEARCH_RFAC=$top/bin/caoi_rfac
CAOI_RFAC=$top/bin/crfac"
angles_symmetry="$folders
CSEARCH_LEED=$top/bin/caoi_leed
CAOI_LEED=$top/bin/cleed_sym
CSEARCH_RFAC=$top/bin/caoi_rfac
CAOI_RFAC=$top/bin/crfac"
everything="$folders
CSEARCH_LEED=$top/bin/phsh.py
PHASESHIFTS_LEED=$top/bin/caoi_leed
CAOI_LEED=$top/bin/cleed_sym
CSEARCH_RFAC=$top/bin/caoi_rfac
CAOI_RFAC=$top/bin/crfac"

# the four scripts have the same lines for "source"
same()
{
    sed -n '/^# ----- the same lines/,/^# ----- end of the same lines/p' "$top/bin/$1"
}
[ "$(same set_env.sh | wc -l)" -gt 20 ] || fail "set_env.sh: the lines for source are missing"
for script in set_env_aoi.sh set_env_csym.sh set_env_aoi_csym.sh; do
    expect "$script" "$(same set_env.sh)" "$(same $script)"
done

# a link to a short form
ln -s "../../cleed it's/bin/set_env_aoi.sh" "$work/other/bin/link.sh"
aoi_csym="$(sh "$top/bin/set_env.sh" --ext aoi sym)"
aoi="$(sh "$top/bin/set_env.sh" --ext aoi)"
csym="$(sh "$top/bin/set_env.sh" --ext sym)"

# as a program, with each shell
for shell in sh bash zsh dash ksh; do
    command -v $shell > /dev/null || continue
    program=$(command -v $shell)
    for script in "$top"/bin/*.sh; do
        $shell -n "$script" || fail "$shell -n $script"
    done
    expect "$shell link" "$aoi" "$(with "$system" "$program" "$work/other/bin/link.sh" 2>&1)"
    expect "$shell set_env_csym.sh" "$csym" "$(with "$system" "$program" "$top/bin/set_env_csym.sh" 2>&1)"
    expect "$shell set_env_aoi_csym.sh" "$aoi_csym" "$(with "$system" "$program" "$top/bin/set_env_aoi_csym.sh" 2>&1)"
    expect "$shell more options" "$aoi_csym" "$(with "$system" "$program" "$top/bin/set_env_aoi.sh" -x sym 2>&1)"
done
if command -v bash > /dev/null; then            # which also looks for the name in PATH
    expect "bash set_env.sh" "$(sh "$top/bin/set_env.sh")" "$(with "$top/bin:$system" bash set_env.sh 2>&1)"
    expect "bash set_env_aoi.sh" "$aoi" "$(with "$top/bin:$system" bash set_env_aoi.sh 2>&1)"
fi

# These shells cannot read the files: there must be a message, and the shell must go on.
for shell in dash ksh; do
    command -v $shell > /dev/null || { echo "there is no $shell"; continue; }
    program=$(command -v $shell)
    for script in set_env.sh set_env_aoi.sh set_env_csym.sh set_env_aoi_csym.sh; do
        echo ". $script --ext aoi; echo \"\$?, \$CSEARCH_LEED, on\"" > dot.sh
        expect "$shell . $script" "1, , on" "$(with "$top/bin:$system" "$program" dot.sh 2> messages)"
        grep -q "Use: eval" messages || fail "$shell . $script: $(cat messages)"
    done
    expect "$shell reads ." "1, , on" "$(with "$top/bin:$system" "$program" < dot.sh 2> messages)"
    grep -q "Use: eval" messages || fail "$shell reads .: $(cat messages)"
done

for shell in bash zsh; do
    command -v $shell > /dev/null || { echo "there is no $shell"; continue; }
    program=$(command -v $shell)
    # run <options for the script>: the variables after "source", which prints nothing itself
    run()
    {
        # shellcheck disable=SC2016
        with "$path" "$program" -euc 'file=$1; show=$2; shift 2; source "$file" "$@"; set +e; eval "$show"' \
            "$shell" "$file" "$show" "$@"
    }
    path=$system
    file="$top/bin/set_env.sh"
    expect "$shell" "$default" "$(run 2>&1)"
    expect "$shell --check" "$default" "$(run --check 2>/dev/null)"
    expect "$shell --verbose" "$default" "$(run --verbose 2>messages)"
    expect "$shell --verbose shows" "$(sh "$file")" "$(cat messages)"
    expect "$shell sym" "$symmetry" "$(run -x sym)"
    expect "$shell aoi" "$angles" "$(run --ext aoi)"
    expect "$shell all" "$everything" "$(run -x aoi sym phsh)"
    # the short forms: with the name alone, with a folder, and as a link
    path="$top/bin:$system"
    file=set_env_csym.sh
    expect "$shell $file" "$symmetry" "$(run 2>&1)"
    file=set_env_aoi.sh
    expect "$shell $file" "$angles" "$(run 2>&1)"
    expect "$shell $file -x sym" "$angles_symmetry" "$(run -x sym 2>&1)"
    file=set_env_aoi_csym.sh
    expect "$shell $file" "$angles_symmetry" "$(run 2>&1)"
    file="../cleed it's/bin/set_env_aoi_csym.sh"
    expect "$shell $file -x phsh" "$everything" "$(run -x phsh 2>&1)"
    if command -v dash > /dev/null; then        # the shell "sh" of Debian and Ubuntu
        mkdir -p dash
        ln -sf "$(command -v dash)" dash/sh
        path="$work/run/dash:$top/bin:$system"
        file=set_env.sh
        expect "$shell with dash" "$default" "$(run 2>&1)"
        file=set_env_aoi.sh
        expect "$shell with dash $file" "$angles" "$(run 2>&1)"
    fi
    path=$system
    file="$work/other/bin/link.sh"
    expect "$shell link" "$angles" "$(run 2>&1)"
    # no names of the script stay in the shell
    # shellcheck disable=SC2016
    expect "$shell names" "" "$(with "$system" "$program" -c 'source "$1" -x sym; set | grep "^_cleed" | grep -v "^_="' \
        "$shell" "$top/bin/set_env.sh")"
    # the name alone, as in the manual; the shell must go on, also after an error
    # shellcheck disable=SC2016
    expect "$shell in PATH" "$top/bin/crfac, 0, on" "$(with "$top/bin:$system" "$program" -c \
        'source set_env.sh --check > /dev/null 2>&1; echo "$CSEARCH_RFAC, $?, on"')"
    # shellcheck disable=SC2016
    expect "$shell after an error" "1, , on" "$(with "$system" "$program" -c \
        'source "$1" --wrong 2>/dev/null; echo "$?, $CLEED_HOME, on"' "$shell" "$top/bin/set_env.sh")"
done

# with CDPATH the command cd may go to another folder and print its name
expect CDPATH "$(sh "$top/bin/set_env.sh")" "$(cd "$top" && CDPATH="$work/other" sh bin/set_env.sh)"

if command -v csh > /dev/null; then
    cat > run.csh <<'END'
source "$CLEED_HOME/bin/set_env.csh"
printenv CLEED_HOME
printenv CLEED_PHASE
printenv CSEARCH_LEED
printenv CSEARCH_RFAC
END
    expect csh "$(echo "$default" | sed 's/^[A-Z_]*=//')" "$(with "$system" CLEED_HOME="$top" csh -f run.csh 2>&1)"
fi

# The programs set_env.sh and set_env.py have the same options. They print commands for the shell on the
# standard output, and all messages on the standard error.
programs="set_env.sh"
[ -z "$python" ] || programs="$programs set_env.py"
for script in $programs; do
    if [ "$script" = set_env.py ]; then start=$python; else start="sh"; fi
    # call <options>: the variables after "eval"
    call()
    {
        # shellcheck disable=SC2016
        with "$path" ${home:+CLEED_HOME="$home"} SHOW="$show" sh -c 'commands=$("$@") || exit 1; eval "$commands"; eval "$SHOW"' sh \
            "$start" "$file" "$@"
    }
    path=$system
    file="$top/bin/$script"
    home=""
    expect "$script" "$default" "$(call)"
    expect "$script --check" "$default" "$(call --check 2>/dev/null)"
    expect "$script sym" "$symmetry" "$(call -x sym)"
    expect "$script aoi" "$angles" "$(call --ext aoi)"
    expect "$script all" "$everything" "$(call -c -x aoi sym phsh 2>/dev/null)"
    expect "$script one by one" "$everything" "$(call -x phsh -x aoi --ext sym)"
    expect "$script --env" "$folders
CSEARCH_LEED=my leed
CSEARCH_RFAC=$top/bin/crfac" "$(call -e "CSEARCH_LEED:my leed" X:1)"
    # shellcheck disable=SC2088
    expect "$script home folder" "CLEED_PHASE=$work/home/cleed/phase" "$(call -e "CLEED_PHASE:~/cleed/phase" | grep PHASE=)"
    # names which the scripts use themselves
    expect "$script names" "CDPATH=/ HOME=/none IFS=e PATH=/none _cleed_file=x check=x file=x folder=/ found=x name=foo\
 names=x option=x usage=x value=foo verbose=x " \
        "$(with "$system" "$start" "$file" -e name:foo value:foo names:x found:x check:x verbose:x file:x folder:/ \
            usage:x option:x PATH:/none CDPATH:/ IFS:e HOME:/none _cleed_file:x 2>&1 |
            sed "/^export C[LS]/d; s/^export //; s/'//g" | LC_ALL=C sort | tr '\n' ' ')"
    expect "$script option" "CSEARCH_LEED=$work/run/leed" "$(cp "$top/bin/cleed_sym" leed; call --leed ./leed | grep LEED=)"
    for name in search sym rfac aoi_leed aoi_rfac phsh; do cp "$top/bin/crfac" my_$name; done
    expect "$script options" "$folders
CSEARCH_LEED=$work/run/my_phsh
PHASESHIFTS_LEED=$work/run/my_aoi_leed
CAOI_LEED=$work/run/my_sym
CSEARCH_RFAC=$work/run/my_aoi_rfac
CAOI_RFAC=$work/run/my_rfac" "$(call --sym ./my_sym --rfac ./my_rfac --aoi-leed ./my_aoi_leed --aoi-rfac ./my_aoi_rfac \
        --search ./my_search --phsh ./my_phsh -x aoi sym phsh --check 2> messages)"
    grep -qF "search: $work/run/my_search" messages || fail "$script --search: $(cat messages)"
    for name in --help --version; do
        expect "$script $name" "" "$(with "$system" "$start" "$file" $name 2> messages || echo "status $?")"
        [ -s messages ] || fail "$script $name shows nothing"
        [ $name = --version ] || grep -q "Copyright 2014 Diamond Light Source Ltd" messages || fail "$script: no notice"
    done
    path="$work/other/bin:$system"
    expect "$script PATH" "CSEARCH_LEED=$work/other/bin/cleed_nsym" "$(call | grep LEED=)"
    # relative folders in PATH (bash changes them itself, therefore with dash if it is there)
    before=$start
    [ "$start" = sh ] && command -v dash > /dev/null && start=dash
    for path in ".:$system" "../run/here:$system" "$system:."; do
        mkdir -p here
        cp "$top/bin/crfac" .
        cp "$top/bin/crfac" here
        case $path in
            *here*) folder="$work/run/here" ;;
            *) folder="$work/run" ;;
        esac
        expect "$script PATH=$path" "CSEARCH_RFAC=$folder/crfac" "$(call | grep RFAC=)"
        rm crfac here/crfac
    done
    start=$before
    path=$system
    ln -s "../../cleed it's/bin/$script" "$work/other/bin/$script"
    file="$work/other/bin/$script"
    expect "$script link" "$default" "$(call)"
    cp "$top/bin/$script" "$work/other/bin/copy"
    file="$work/other/bin/copy"
    home=$top
    expect "$script CLEED_HOME" "$default" "$(call)"
    home="../cleed it's"
    expect "$script relative folders" "CLEED_HOME=$top
CLEED_PHASE=$work/home/cleed/phase" "$(call -e CLEED_PHASE:../home/cleed/phase | grep "HOME=\|PHASE=")"

    # a real folder with these characters: nothing is replaced
    mkdir -p "$work/a\$HOME ~/bin" "$work/a\$HOME ~/phase"
    cp "$top/bin/cleed_nsym" "$top/bin/crfac" "$top/bin/csearch" "$top/bin/$script" "$work/a\$HOME ~/bin"
    cp "$top/phase/Ni.phs" "$work/a\$HOME ~/phase"
    dollar="CLEED_HOME=$work/a\$HOME ~
CLEED_PHASE=$work/a\$HOME ~/phase
CSEARCH_LEED=$work/a\$HOME ~/bin/cleed_nsym
CSEARCH_RFAC=$work/a\$HOME ~/bin/crfac"
    home="$work/a\$HOME ~"
    expect "$script \$HOME" "$dollar" "$(call)"
    file="$work/a\$HOME ~/bin/$script"
    home=""
    expect "$script in \$HOME" "$dollar" "$(call --check 2>/dev/null)"

    file="$top/bin/$script"
    # wrong <text of the message> <options>
    wrong()
    {
        text=$1
        shift
        if out=$(with "$system" "$start" "$file" "$@" 2> messages); then fail "$script $*: status 0"; fi
        [ -z "$out" ] || fail "$script $*: $out"
        grep -q -e "$text" messages || fail "$script $*: $(cat messages)"
    }
    rm -f cleed.ini
    wrong "--wrong" --wrong
    wrong "abc" abc
    wrong "xyz" -x sym xyz
    wrong "value\|expected" -x
    wrong "--ext" --ext -c
    wrong "value\|expected" -e
    wrong "<var>:<value>\|name of a variable" -e novalue
    wrong "<var>:<value>\|name of a variable" -e 1a:b
    wrong "<var>:<value>\|name of a variable" -e "A
:b"
    wrong "<var>:<value>\|name of a variable" -e "A;touch wrong;B:c"
    wrong "--leed" --leed
    wrong "/none" --leed /none
    wrong "Ni.phs" --leed "$top/phase/Ni.phs"
    wrong "phase" --leed "$top/phase"
    wrong "none" --rfac none
    wrong "CLEED_HOME" -e "CLEED_HOME:$work/none"
    wrong "CLEED_PHASE" -e "CLEED_PHASE:$work/none"
    wrong "[*].phs" --check -e "CLEED_PHASE:$work/run"
    wrong "CSEARCH_LEED" --check -e "CSEARCH_LEED:my leed"
    wrong "CAOI_RFAC" --check -x aoi -e "CAOI_RFAC:none"
    wrong "none" --check --search none
    [ ! -e wrong ] || fail "$script starts a program from the name of a variable"
    [ ! -e cleed.ini ] || fail "$script writes a file after an error"
done

if [ -n "$python" ]; then
    ini()
    {
        with "$system" "$python" "$top/bin/set_env.py" "$@" > /dev/null || fail "set_env.py $*"
    }
    ini
    expect "cleed.ini" "; CLEED environment values set by: set_env.py
[ENVIRONMENT]
$default" "$(sed '/^$/d' cleed.ini)"
    printf '[OTHER]\nKey=100%%\n[ENVIRONMENT]\n; text\nCSEARCH_LEED=old\nCSEARCH_RFAC = my rfac\nX=%%APPDATA%%\n' > in.ini
    ini -i in.ini -o out.ini
    expect "INI file" "Key=100%
CSEARCH_LEED=old
CSEARCH_RFAC=my rfac
X=%APPDATA%
$folders" "$(grep "=" out.ini)"
    ini -i in.ini -o in.ini -x sym -e X:2          # the same file; the options have priority
    expect "INI file and -x" "CSEARCH_LEED=$top/bin/cleed_sym
CSEARCH_RFAC=$top/bin/crfac
X=2" "$(grep "=" in.ini | grep '^[CX]' | grep -v ^CLEED | sort)"
    # ~ in the options, and --verbose
    cp "$top/bin/cleed_sym" "$work/home/leed"
    # shellcheck disable=SC2088
    with "$system" "$python" "$top/bin/set_env.py" -v --leed "~/leed" -o "~/out.ini" > /dev/null 2> messages
    expect "set_env.py --verbose" "4 1" "$(grep -c "^export " messages) $(grep -cF "INI file '$work/home/out.ini'" messages)"
    expect "set_env.py --leed ~" "CSEARCH_LEED=$work/home/leed" "$(grep LEED= "$work/home/out.ini")"
    # folders in an INI file: names of real folders stay, others may contain ~
    with "$system" CLEED_HOME="$work/a\$HOME ~" "$python" "$top/bin/set_env.py" -o out.ini > /dev/null
    ini -i out.ini -o out.ini
    expect "INI file, \$HOME" "$dollar" "$(grep "=" out.ini)"
    printf '[ENVIRONMENT]\nCLEED_PHASE=~/cleed/phase\n' > in.ini
    ini -i in.ini -o out.ini
    expect "INI file, ~" "CLEED_PHASE=$work/home/cleed/phase" "$(grep "PHASE=" out.ini)"
    printf '[DEFAULT]\nX=3\n' > in.ini            # a file of the old version
    ini -i in.ini -o out.ini
    expect "INI file with DEFAULT" "X=3
$default" "$(sed '1,/ENVIRONMENT/d; /^$/d' out.ini)"
    echo "CSEARCH_LEED=old" > in.ini
    wrong "section" -i in.ini
    printf '[ENVIRONMENT]\nA B=1\n' > in.ini
    wrong "name of a variable" -i in.ini
    wrong "none.ini" -i none.ini
    # the file cannot be written: the commands are there. The status is 1 if the user asked for the file.
    commands="$(with "$system" "$python" "$top/bin/set_env.py")"
    expect "no INI file" "$commands
status 1" "$(with "$system" "$python" "$top/bin/set_env.py" -o none/x.ini 2> messages; echo "status $?")"
    grep -q "none/x.ini" messages || fail "no INI file: $(cat messages)"
    rm cleed.ini
    mkdir cleed.ini
    expect "no cleed.ini" "$commands
status 0" "$(with "$system" "$python" "$top/bin/set_env.py" 2> messages; echo "status $?")"
    grep -q "cleed.ini" messages || fail "no cleed.ini: $(cat messages)"
fi
exit $failed
