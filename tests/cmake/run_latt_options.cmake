# Options, output format, angle of the unit cell and wrong input of latt.
# Variables: PROGRAM
cmake_minimum_required(VERSION 3.16)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/latt options")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

function(run)
    execute_process(COMMAND "${PROGRAM}" ${ARGN} WORKING_DIRECTORY "${dir}"
        TIMEOUT 60 RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(code "${code}" PARENT_SCOPE)
    set(out "${out}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

# good(<name> <number of atoms> <comment> <option>...): writes <dir>/<name>.xyz and checks that it is
# an XYZ file: the number, exactly one line of comment, then an element and three numbers for each atom
function(good name number comment)
    run(${ARGN} -o "${name}.xyz")
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${name}: ${code} ${err}")
    endif()
    file(READ "${dir}/${name}.xyz" text)
    string(REPLACE ";" "," text "${text}")
    string(REGEX REPLACE "\n$" "" text "${text}")
    string(REPLACE "\n" ";" lines "${text}")
    list(GET lines 0 first)
    list(GET lines 1 second)
    list(REMOVE_AT lines 0 1)
    list(LENGTH lines n)
    if(NOT first EQUAL number OR NOT n EQUAL number OR NOT second STREQUAL comment)
        message(FATAL_ERROR "${name}: ${number} atoms expected, '${comment}': ${n} in ${text}")
    endif()
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "^[A-Z][a-z]? +-?[0-9]+\\.[0-9]+ +-?[0-9]+\\.[0-9]+ +-?[0-9]+\\.[0-9]+$")
            message(FATAL_ERROR "${name}: ${line}")
        endif()
    endforeach()
    set(lines "${lines}" PARENT_SCOPE)
    set(out "${out}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

function(bad name message)
    file(REMOVE "${dir}/bad.xyz")
    run(${ARGN})
    if(NOT code EQUAL 1 OR NOT err MATCHES "error|ERROR" OR NOT err MATCHES "${message}")
        message(FATAL_ERROR "${name}: ${code} ${err}")
    endif()
endfunction()

# ---- the lattice of a file, whatever the order of the options is ----
# (b1 is -a1, so the cell is turned by 180 degrees)
file(WRITE "${dir}/po.latt" "a1: 3 0 0\na2: 0 4 0\na3: 0 0 -5\npb: Po_test 0 0 0\npb: O 1.5 2 -2.5\nnl: 1\nuc: 1\n")
good(plain 2 "# (0,0,1)" -i po.latt)
if(NOT lines STREQUAL "Po   0.000   0.000   0.000;O   -1.500  -2.000  -2.500" OR NOT err STREQUAL "")
    message(FATAL_ERROR "plain: ${lines} ${err}")
endif()
file(READ "${dir}/plain.xyz.inf" text)
if(NOT text MATCHES "bas\\[0\\] = Po_test ")
    message(FATAL_ERROR "the name of the file is not in the control output: ${text}")
endif()
set(expected "${lines}")
foreach(options "-t;fcc;-i;po.latt" "-i;po.latt;-t;fcc" "--input;po.latt;--lattice;hcp;-a;2.5")
    good(order 2 "# (0,0,1)" ${options})
    if(NOT lines STREQUAL expected OR NOT err MATCHES "warning.*-t is ignored.*po.latt")
        message(FATAL_ERROR "${options}: ${lines} ${err}")
    endif()
endforeach()

# ---- lattice types: number and distance of the layers ----
foreach(case "fcc|0.500" "bcc|0.500" "dia|0.250" "diamond|0.250" "hcp|0.795")
    string(REPLACE "|" ";" case "${case}")
    list(GET case 0 type)
    list(GET case 1 distance)
    run(-t ${type} -a 1 --max-cells 1 --max-layers 2 -o type.xyz)
    file(READ "${dir}/type.xyz.inf" text)
    if(NOT code EQUAL 0 OR NOT text MATCHES "shortest/longest layer distance = ${distance} /")
        message(FATAL_ERROR "${type}: ${code} ${err} ${text}")
    endif()
endforeach()

# ---- one line of comment, also with a script ----
set(nickel -t fcc -a 3.52 -n Ni_BVH -h 1 -k 1 -l -1 --max-cells 1 --max-layers 1)
good(no_script 1 "# (1,1,-1)" ${nickel})
good(script 1 "#jmolscript: spacefill 50% # (1,1,-1)" ${nickel} -s "jmolscript: spacefill 50%")
good(script_hash 1 "# text # (1,1,-1)" ${nickel} --script "# text")
good(script_lines 1 "#two lines # (1,1,-1)" ${nickel} -s "two\nlines")
good(stdout 1 "# (0,0,1)" -n C --max-cells 1 --max-layers 1)

# ---- the angle between b1 and b2 is 90 degrees or more, with a tolerance of 0.001 radian ----
# cell(<name> <a1> <a2> <b2x> <b2y>): b2x and b2y in 0.001 Angstrom
function(cell name a1 a2 b2x b2y)
    file(WRITE "${dir}/cell.latt" "a1: ${a1} 0\na2: ${a2} 0\na3: 0 0 5\npb: Ni 0 0 0\nnl: 1\nuc: 1\nil: 1000\n")
    run(-i cell.latt -o cell.xyz)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${name}: ${code} ${err}")
    endif()
    file(READ "${dir}/cell.xyz.inf" text)
    if(NOT text MATCHES " b2 = \\( *(-?)([0-9]+)\\.([0-9]+), *([0-9]+)\\.([0-9]+), *-?0\\.000\\)" AND
       NOT text MATCHES " b2 = \\( *(-?)([0-9]+)\\.([0-9]+). *([0-9]+)\\.([0-9]+). *-?0\\.000\\)")
        message(FATAL_ERROR "${name}: ${text}")
    endif()
    math(EXPR dx "${CMAKE_MATCH_1}1 * (${CMAKE_MATCH_2} * 1000 + 1${CMAKE_MATCH_3} - 1000) - (${b2x})")
    math(EXPR dy "${CMAKE_MATCH_4} * 1000 + 1${CMAKE_MATCH_5} - 1000 - (${b2y})")
    if(dx GREATER 2 OR dx LESS -2 OR dy GREATER 2 OR dy LESS -2)
        message(FATAL_ERROR "${name}: b2 = (${b2x}, ${b2y}) expected: ${text}")
    endif()
endfunction()
# a right angle, rounded: 0.0005 radian less than 90 degrees
cell(small_right "2 0" "0.0015 3" 1 3000)
cell(large_right "20 0" "0.015 30" 15 30000)
cell(huge_right "200 0" "0.15 300" 150 300000)
# 0.002 radian less than 90 degrees
cell(small_oblique "2 0" "0.006 3" -1994 3000)
cell(large_oblique "20 0" "0.06 30" -19940 30000)
cell(huge_oblique "200 0" "0.6 300" -199400 300000)
# more than 90 degrees
cell(small_wide "2 0" "-0.006 3" -6 3000)
cell(large_wide "20 0" "-0.06 30" -60 30000)
# hexagonal
cell(tiny_hexagon "0.13 0" "0.065 0.112583" -65 113)
cell(tiny_square "0.08 0" "0 0.09" 0 90)
cell(hexagon "2.5 0" "1.25 2.165064" -1250 2165)
cell(large_hexagon "50 0" "25 43.301270" -25000 43301)

# ---- help ----
foreach(options "-h" "--help" "-k|1|-h")
    string(REPLACE "|" ";" options "${options}")
    run(${options})
    if(NOT code EQUAL 0 OR NOT out MATCHES "usage: latt.*--max-displacement.*--max-atoms")
        message(FATAL_ERROR "${options}: ${code} ${out} ${err}")
    endif()
    # each option which the program knows must be listed
    foreach(option -a -c -d -h -i -k -l -n -o -s -t -V --atom --help --input --lattice --max-atoms --max-cells
            --max-displacement --max-layers --output --script --version)
        if(NOT out MATCHES "[ \n]${option}[ \n]")
            message(FATAL_ERROR "${option} is not in the help text: ${out}")
        endif()
    endforeach()
endforeach()

# ---- wrong options ----
foreach(case "-t|hpc|not a lattice type" "-t|FCC|not a lattice type" "-t|fccx|not a lattice type" "-T|unknown option"
        "--foo|unknown option" "-a3.52|unknown option" "-|unknown option" "x|SYNTAX" "-a|x|not a valid number"
        "-a|3,52|not a valid number" "-a|-t|not a valid number" "-a|0|not a valid number" "-a|-1|not a valid number"
        "-a|nan|not a valid number" "-c|-1|not a valid number" "-c|1x|not a valid number" "-d|x|not a valid number"
        "-b|3|input file" "-h|0.4|integer" "-h|x|not a valid number" "-k|1.5|integer" "-l|-h|not a valid number"
        "--max-layers|-1|not a valid number" "--max-layers|1.5|integer" "--max-cells|x|not a valid number"
        "--max-atoms|-5|not a valid number" "--max-atoms|1e30|not a valid number" "-n|1|starts with a letter" "-i|none.latt|none.latt" "-l|0|Miller indices are zero")
    string(REGEX REPLACE "^(.*)\\|([^|]*)$" "\\1" options "${case}")
    string(REGEX REPLACE "^.*\\|([^|]*)$" "\\1" message "${case}")
    string(REPLACE "|" ";" options "${options}")
    bad("${case}" "${message}" ${options} -o bad.xyz)
    if(EXISTS "${dir}/bad.xyz" AND NOT case MATCHES "none.latt|zero")
        message(FATAL_ERROR "${case}: there is an output file")
    endif()
endforeach()

# empty values (a function would drop them)
foreach(option -a -h -i -n -o -t)
    execute_process(COMMAND "${PROGRAM}" ${option} "" --max-atoms 10000 WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 1 OR NOT err MATCHES "error")
        message(FATAL_ERROR "empty value of ${option}: ${code} ${err}")
    endif()
endforeach()
execute_process(COMMAND "${PROGRAM}" -s "" -o empty.xyz WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET)
file(READ "${dir}/empty.xyz" text LIMIT 100)
if(NOT code EQUAL 0 OR NOT text MATCHES "^500\n# \\(0;0;1\\)\nC ")
    message(FATAL_ERROR "empty script: ${code} ${text}")
endif()

# ---- wrong lines in the input file ----
foreach(line "a1: 3 0" "a2: 0 3,5 0" "a3: x 0 0" "m1: 1" "m2: 0 y" "pb: O 0 0" "pb: O 0 0,5 1" "po: O" "pb:"
        "nl: -1" "nl: 1.5" "nl: x" "uc: -2" "uc:" "il: 0" "il: -5" "il: x" "a1: 1 0 nan" "a3: 0 0 -5,5" "il: 5,5" "nl: 1,5")
    file(WRITE "${dir}/wrong.latt" "a1: 3 0 0\na2: 0 3 0\na3: 0 0 -5\npb: O 0 0 0\n${line}\nnl: 1\n")
    bad("${line}" "wrong values.*${line}" -i wrong.latt -o bad.xyz)
endforeach()
foreach(case "a2: 0 3 0\na3: 0 0 -5|missing" "a1: 3 0 0\na2: 0 3 0|missing" "a1: 3 0 0\na2: 6 0 0\na3: 0 0 -5|in one plane"
        "a1: 3 0 0\na2: 0 3 0\na3: 0 0 -5\nm1: 1 1\nm2: 2 2|in one plane")
    string(REPLACE "|" ";" case "${case}")
    list(GET case 0 text)
    list(GET case 1 message)
    file(WRITE "${dir}/wrong.latt" "${text}\npb: O 0 0 0\n")
    bad("${text}" "${message}" -i wrong.latt -o bad.xyz)
endforeach()
file(WRITE "${dir}/wrong.latt" "a1: 3 0 0\na2: 0 3 0\na3: 0 0 -5\n")
bad(no_atoms "no atoms" -i wrong.latt -o bad.xyz)
string(REPEAT "pb: O 0 0 0\n" 256 atoms)
file(WRITE "${dir}/many.latt" "a1: 3 0 0\na2: 0 3 0\na3: 0 0 -5\n${atoms}nl: 1\nuc: 1\n")
good(many 256 "# (0,0,1)" -i many.latt)
file(APPEND "${dir}/many.latt" "pb: O 0 0 0\n")
bad(too_many "more than 256 atoms" -i many.latt -o bad.xyz)

# lines without a known key, and text behind the values, are ignored
file(WRITE "${dir}/other.latt" "# text\n\nc: title\n a1: x\na1: 3 0 0 text\r\na2: 0 4 0\na3: 0 0 -5\nzz: 1\n"
     "pb: Po 0 0 0 dr3 0.1 0.1 0.1\npo: O 1.5 2 -2.5 +x1\nnl: 1 layer\nuc: 1\nq\na1: x\n")
good(other 2 "# (0,0,1)" -i other.latt)
if(NOT lines STREQUAL expected)
    message(FATAL_ERROR "other: ${lines}")
endif()
