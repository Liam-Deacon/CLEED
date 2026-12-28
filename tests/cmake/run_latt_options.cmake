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
    file(READ "${dir}/${name}.xyz.inf" text)
    set(inf "${text}" PARENT_SCOPE)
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
if(NOT lines STREQUAL "Po   0.000   0.000   0.000;O   -1.500  -2.000  -2.500" OR err MATCHES "warning|error \\(")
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

good(order_b 2 "# (0,0,1)" -b 3 -i po.latt)
if(NOT lines STREQUAL expected OR NOT err MATCHES "warning.*-b is ignored.*po.latt")
    message(FATAL_ERROR "-b with -i: ${lines} ${err}")
endif()

# ---- position of all atoms of a cell without right angles ----
# (calculated separately: the highest atom is at the origin, b1 is parallel to x, z is the normal)
file(WRITE "${dir}/oblique.latt" "a1: 3.1 0.2 -0.4\na2: 0.7 3.6 0.5\na3: -0.3 0.9 5.2\n"
     "pb: Ni 0 0 0\npb: O 0.4 0.7 1.1\npb: Cu 1.6 1.9 2.6\nnl: 1\nuc: 1\nil: 100\n")
foreach(case "0|0|1|1.073   1.386  -1.435|1.373   2.244  -2.451" "1|2|-1|2.097  -0.199  -0.832|3.363  -0.625  -1.110"
        "-1|1|2|1.725  -1.171  -0.885|2.523  -1.909  -1.709" "2|-1|0|1.612  -1.478  -0.591|2.790  -2.153  -0.714")
    string(REPLACE "|" ";" case "${case}")
    list(GET case 0 h)
    list(GET case 1 k)
    list(GET case 2 l)
    list(GET case 3 oxygen)
    list(GET case 4 nickel_atom)
    good(oblique 3 "# (${h},${k},${l})" -i oblique.latt -h ${h} -k ${k} -l ${l})
    string(REPLACE "-0.000" " 0.000" lines "${lines}")
    if(NOT lines STREQUAL "Cu   0.000   0.000   0.000;O    ${oxygen};Ni   ${nickel_atom}")
        message(FATAL_ERROR "oblique cell ${h} ${k} ${l}: ${lines}")
    endif()
endforeach()

# ---- the two sides of GaAs(111): the other element is on top ----
file(WRITE "${dir}/gaas.latt" "a1: 2.8265 0 2.8265\na2: 2.8265 2.8265 0\na3: 0 2.8265 2.8265\n"
     "pb: Ga 0 0 0\npb: As 1.41325 1.41325 1.41325\nnl: 2\nuc: 0\nil: 3\n")
foreach(case "1|As0.000Ga-2.448As-3.264Ga-5.712" "-1|Ga0.000As-2.448Ga-3.264As-5.712")
    string(REPLACE "|" ";" case "${case}")
    list(GET case 0 h)
    list(GET case 1 layers)
    run(-i gaas.latt -h ${h} -k ${h} -l ${h} -o gaas.xyz)
    file(STRINGS "${dir}/gaas.xyz" lines REGEX "^[A-Z][a-z] ")
    string(REGEX REPLACE "(^|;)([A-Z][a-z]) +[-0-9.]+ +[-0-9.]+ +([-0-9.]+)" "\\2\\3;" lines "${lines}")
    list(REMOVE_DUPLICATES lines)
    string(REPLACE ";" "" lines "${lines}")
    string(REPLACE "-0.000" "0.000" lines "${lines}")
    if(NOT code EQUAL 0 OR NOT lines STREQUAL layers)
        message(FATAL_ERROR "GaAs ${h} ${h} ${h}: ${lines} ${err}")
    endif()
endforeach()

# ---- the order of the atoms in the file has no effect on the top layer ----
set(atom_ni "pb: Ni 0 0 0\n")
set(atom_o "pb: O 0.4 0.2 1\n")
foreach(order "atom_o;atom_ni" "atom_ni;atom_o")
    list(GET order 0 first)
    list(GET order 1 second)
    file(WRITE "${dir}/order.latt" "a1: 2 0 0\na2: 0 3 0\na3: 0 0 5\n${${first}}${${second}}uc: 0\nnl: 1\nil: 6\n")
    run(-i order.latt -o order.xyz)
    file(STRINGS "${dir}/order.xyz" lines REGEX "^[A-Z]")
    file(READ "${dir}/order.xyz.inf" text)
    if(NOT code EQUAL 0 OR NOT lines MATCHES "^O[^N]*;Ni[^O]*$" OR NOT text MATCHES "distance = 1.000 /1.000")
        message(FATAL_ERROR "order of the atoms ${order}: ${lines} ${text}")
    endif()
endforeach()

# ---- very small and very skewed cells ----
# vectors(<name> <number of atoms> <text> <comment> <option>...): the control output must contain the text
function(vectors name number text)
    good(${name} ${number} ${ARGN})
    string(REPLACE "-0.000" " 0.000" inf "${inf}")
    string(FIND "${inf}" "${text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "${name}: ${text} expected: ${inf}")
    endif()
    set(inf "${inf}" PARENT_SCOPE)
endfunction()
# the distance of the planes is 0.0024 Angstrom, less than the tolerance for positions
vectors(small_cell 3 "layer distance = 0.002 /0.002" "# (3,2,1)" -t fcc -a 0.018 -h 3 -k 2 -l 1 --max-cells 1 --max-layers 3)
vectors(small_cell 3 "b1 = (  0.022;   0.000;   0.000)" "# (3,2,1)" -t fcc -a 0.018 -h 3 -k 2 -l 1 --max-cells 1 --max-layers 3)
vectors(small_hcp 2 "distance = 0.002 /0.002" "# (0,0,1)" -t hcp -a 2.5 -c 0.005 --max-cells 1 --max-layers 1)
# the smallest a: the normal of the surface is still correct
vectors(smallest 1 "b1 = (  0.007;   0.000;   0.000)" "# (0,1,0)" -t fcc -a 0.01 -k 1 -l 0 --max-cells 1 --max-layers 1)
file(WRITE "${dir}/skew.latt" "a1: 1 0 0\na2: 100 1 0\na3: 0 0 5\npb: O 0 0 0\nuc: 1\nnl: 2\n")
vectors(skew 2 "b2 = (  0.000;   1.000;   0.000)" "# (0,0,1)" -i skew.latt)
file(WRITE "${dir}/skew.latt" "a1: 1 0 0\na2: 0 1 0\na3: 0 1e7 1\npb: O 0 0 0\nuc: 1\nnl: 1\n")
vectors(very_skew 1 "b3 = (  0.000;   0.000;  -1.000): [0; 10000000; -1]" "# (0,0,1)" -i skew.latt)

# ---- Miller indices refer to the cell after m1 and m2 were applied ----
set(cell "a1: 3 0 0\na2: 0 4 0\na3: 0 0 6\npb: O 0 0 0\nuc: 1\nnl: 1\n")
file(WRITE "${dir}/cell.latt" "${cell}")
vectors(small 1 "b1 = (  5.000;   0.000;   0.000): [-1; 1; 0]" "# (1,1,0)" -i cell.latt -h 1 -k 1 -l 0)
file(WRITE "${dir}/cell.latt" "${cell}m1: 2 0\n")
vectors(large 1 "b2 = (  0.000;   7.211;   0.000): [-1; 1; 0]" "# (1,1,0)" -i cell.latt -h 1 -k 1 -l 0)
# the indices of fcc and bcc are those of the cube, in units of a/2
vectors(bcc 1 "b2 = ( -1.657;   2.343;   0.000): [0; 0; -2]" "# (1,-1,0)" -t bcc -a 2.87 -h 1 -k -1 -l 0
    --max-cells 1 --max-layers 1)

# ---- distance of the layers ----
file(WRITE "${dir}/layers.latt" "a1: 1 0 0\na2: 0 1 0\na3: 0 0 5\npb: O 0 0 0\nuc: 1\nnl: 2\n")
vectors(layers 2 "distance = 5.000 /5.000" "# (0,0,1)" -i layers.latt)
vectors(layers 2 "|normal| =   1.000" "# (0,0,1)" -i layers.latt)
vectors(one_layer 1 "all atoms are in one layer" "# (0,0,1)" -t fcc --max-cells 1 --max-layers 1)
if(inf MATCHES "layer distance")
    message(FATAL_ERROR "distance of one layer: ${inf}")
endif()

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
# the long names of the options
good(long_options 1 "# (0,0,1)" --lattice fcc -a 3.52 --atom Ni_BVH --max-displacement 40 --max-cells 1 --max-layers 1)
if(NOT lines STREQUAL "Ni   0.000   0.000   0.000")
    message(FATAL_ERROR "--atom: ${lines}")
endif()
good(long_displacement 10 "# (7,7,2)" -h 7 -k 7 -l 2 --max-displacement 16 --max-cells 1 --max-layers 10)
bad(short_displacement "no unit cell found" -h 7 -k 7 -l 2)

# ---- without -o: only the atoms on the standard output ----
file(READ "${dir}/no_script.xyz" text)
run(${nickel})
if(NOT code EQUAL 0 OR NOT out STREQUAL text OR NOT err MATCHES "Final vectors.*Atoms in list = 1")
    message(FATAL_ERROR "standard output: ${code} ${out} ${err}")
endif()
execute_process(COMMAND "${PROGRAM}" WORKING_DIRECTORY "${dir}" INPUT_FILE "${dir}/po.latt"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
file(READ "${dir}/plain.xyz" text)
if(NOT code EQUAL 0 OR NOT out STREQUAL text OR NOT err MATCHES "Atoms in list = 2")
    message(FATAL_ERROR "standard input: ${code} ${out} ${err}")
endif()

# an old file stays if the input is wrong
file(WRITE "${dir}/wrong.latt" "a1: 3 0\n")
foreach(case "-i|none.latt" "-i|wrong.latt" "-l|0" "-h|7|-k|7|-l|2" "--max-atoms|1")
    string(REPLACE "|" ";" case "${case}")
    file(WRITE "${dir}/old.xyz" "old")
    run(${case} -o old.xyz)
    file(READ "${dir}/old.xyz" text)
    if(NOT code EQUAL 1 OR NOT text STREQUAL "old")
        message(FATAL_ERROR "${case}: ${code}, the old file contains now ${text}")
    endif()
endforeach()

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
        "--max-atoms|-5|not a valid number" "--max-atoms|1e30|not a valid number" "-n|1|starts with a letter" "-n|Nickel|symbol of an element" "--atom|Qq_BVH|symbol of an element" "-i|none.latt|none.latt" "-l|0|Miller indices are zero")
    string(REGEX REPLACE "^(.*)\\|([^|]*)$" "\\1" options "${case}")
    string(REGEX REPLACE "^.*\\|([^|]*)$" "\\1" message "${case}")
    string(REPLACE "|" ";" options "${options}")
    bad("${case}" "${message}" ${options} -o bad.xyz)
    if(EXISTS "${dir}/bad.xyz")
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
        "nl: -1" "nl: 1.5" "nl: x" "uc: -2" "uc:" "il: 0" "il: -5" "il: x" "a1: 1 0 nan" "a3: 0 0 -5,5" "il: 5,5" "nl: 1,5" "a1: 3# 0 0" "a2: 0 3 0," "pb: O# 0 0")
    file(WRITE "${dir}/wrong.latt" "a1: 3 0 0\na2: 0 3 0\na3: 0 0 -5\npb: O 0 0 0\n${line}\nnl: 1\n")
    bad("${line}" "wrong values.*${line}" -i wrong.latt -o bad.xyz)
endforeach()
foreach(case "a1: 3 0 0\na2: 0 3 0\na3: 3 3 0|in one plane" "a2: 0 3 0\na3: 0 0 -5|missing" "a1: 3 0 0\na2: 0 3 0|missing" "a1: 3 0 0\na2: 6 0 0\na3: 0 0 -5|in one plane"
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

# ---- very large numbers: a message at once, or no more cells than the image has ----
set(cell "a1: 3 0 0\na2: 0 3 0\na3: 0 0 3\npb: O 0 0 0\n")
file(WRITE "${dir}/many.latt" "${cell}uc: 1000000000\nnl: 1\nil: 30\n")
good(many_cells 100 "# (0,0,1)" -i many.latt)
foreach(case "uc: 1\nnl: 2147483647" "uc: 0\nnl: 2147483647" "uc: 0\nil: 1e300" "uc: 0\npb: O 0 0 -1e300"
        "uc: 0\npb: O 1e300 0 0")
    file(WRITE "${dir}/many.latt" "${cell}${case}\n")
    bad(many "too many atoms" -i many.latt)
endforeach()

# a comment directly behind the last number, and a name which is not that of an element
file(WRITE "${dir}/comments.latt" "a1: 3. 0. 0.;\na2: 0 4 0#text\na3: 0 0 -5;\npb: Po 0 0 0;\n"
     "po: O 1.5 2 -2.5#\nnl: 1;\nuc: 1#\n")
good(comments 2 "# (0,0,1)" -i comments.latt)
if(NOT lines STREQUAL expected OR err MATCHES "warning|error \\(")
    message(FATAL_ERROR "comments: ${lines} ${err}")
endif()
file(WRITE "${dir}/name.latt" "a1: 3 0 0\na2: 0 4 0\na3: 0 0 -5\npb: Nickel 0 0 0\nnl: 1\nuc: 1\n")
run(-i name.latt -o name.xyz)
if(NOT code EQUAL 0 OR NOT err MATCHES "warning.*'Nickel'.*symbol of an element")
    message(FATAL_ERROR "name of an atom: ${code} ${err}")
endif()
# a mixed site gets the symbol of its first element, with a warning
file(WRITE "${dir}/mixed.latt" "a1: 3 0 0\na2: 0 4 0\na3: 0 0 -5\npb: Cu_BVH*0.3+Ni_BVH*0.7 0 0 0\nnl: 1\nuc: 1\n")
good(mixed 1 "# (0,0,1)" -i mixed.latt)
if(NOT lines MATCHES "^Cu " OR NOT err MATCHES "warning.*mixed site 'Cu_BVH.0.3.Ni_BVH.0.7' are written as the first element")
    message(FATAL_ERROR "mixed site: ${lines} ${err}")
endif()
