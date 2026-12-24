if(NOT DEFINED PROGRAM)
  message(FATAL_ERROR "PROGRAM is required")
endif()
if(NOT DEFINED LEED_PROGRAM)
  message(FATAL_ERROR "LEED_PROGRAM is required")
endif()
if(NOT DEFINED RFAC_PROGRAM)
  message(FATAL_ERROR "RFAC_PROGRAM is required")
endif()
if(NOT DEFINED INPUT)
  message(FATAL_ERROR "INPUT is required")
endif()
if(NOT DEFINED BULK)
  message(FATAL_ERROR "BULK is required")
endif()
if(NOT DEFINED CTR)
  message(FATAL_ERROR "CTR is required")
endif()
if(NOT DEFINED OUT_BASENAME)
  set(OUT_BASENAME "csearch_e2e")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/clean_environment.cmake")

set(workdir "${CMAKE_CURRENT_BINARY_DIR}/e2e-${OUT_BASENAME}")
file(REMOVE_RECURSE "${workdir}")
file(MAKE_DIRECTORY "${workdir}")

set(inp_dst "${workdir}/${OUT_BASENAME}.inp")
set(bul_dst "${workdir}/${OUT_BASENAME}.bul")
set(ctr_dst "${workdir}/${OUT_BASENAME}.ctr")

configure_file("${INPUT}" "${inp_dst}" COPYONLY)
configure_file("${BULK}" "${bul_dst}" COPYONLY)
configure_file("${CTR}" "${ctr_dst}" COPYONLY)

get_filename_component(leed_dir "${LEED_PROGRAM}" DIRECTORY)
get_filename_component(leed_name "${LEED_PROGRAM}" NAME)
get_filename_component(rfac_dir "${RFAC_PROGRAM}" DIRECTORY)
get_filename_component(rfac_name "${RFAC_PROGRAM}" NAME)

if(WIN32)
  set(path_sep ";")
else()
  set(path_sep ":")
endif()

set(path_prefix "${leed_dir}")
if(NOT rfac_dir STREQUAL leed_dir)
  set(path_prefix "${path_prefix}${path_sep}${rfac_dir}")
endif()
if(DEFINED ENV{PATH})
  set(path_value "${path_prefix}${path_sep}$ENV{PATH}")
else()
  set(path_value "${path_prefix}")
endif()

set(path_value_escaped "${path_value}")
if(WIN32)
  # Keep PATH as a single argument for `cmake -E env` (CMake treats ';' as a list separator).
  string(REPLACE ";" "\\;" path_value_escaped "${path_value}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
          "PATH=${path_value_escaped}"
          "CSEARCH_LEED=${leed_name}"
          "CSEARCH_RFAC=${rfac_name}"
          "${PROGRAM}" -i "${inp_dst}" -s sx -d 0.1
  WORKING_DIRECTORY "${workdir}"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE stdout
  ERROR_VARIABLE stderr
)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "csearch failed (rc=${rc})\nstdout:\n${stdout}\nstderr:\n${stderr}")
endif()

set(expected_files
  "${workdir}/${OUT_BASENAME}.log"
  "${workdir}/${OUT_BASENAME}.par"
  "${workdir}/${OUT_BASENAME}.bsr"
  "${workdir}/${OUT_BASENAME}.res"
  "${workdir}/${OUT_BASENAME}.dum"
  "${workdir}/${OUT_BASENAME}.pmin"
  "${workdir}/${OUT_BASENAME}.rmin"
  "${workdir}/${OUT_BASENAME}.bmin"
  "${workdir}/${OUT_BASENAME}.ver"
  "${workdir}/${OUT_BASENAME}.out"
)

foreach(path IN LISTS expected_files)
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "expected output file missing: ${path}\nstdout:\n${stdout}\nstderr:\n${stderr}")
  endif()
endforeach()

file(READ "${workdir}/${OUT_BASENAME}.log" log_contents)
foreach(needle IN ITEMS "CSEARCH - version" "=> Revision: " "=> SIMPLEX SEARCH" "rf:")
  string(FIND "${log_contents}" "${needle}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "expected to find ${needle} in ${OUT_BASENAME}.log")
  endif()
endforeach()

file(READ "${workdir}/${OUT_BASENAME}.ver" ver_contents)
string(REGEX MATCH "^[0-9]+[ ]+[0-9]+[ ]+${OUT_BASENAME}" ver_header_match "${ver_contents}")
if(ver_header_match STREQUAL "")
  message(FATAL_ERROR "unexpected ${OUT_BASENAME}.ver header (expected: \"ndim mpts ${OUT_BASENAME}\")")
endif()

# search(<project> <input text> <arguments ...>): in the work folder. Sets rc, stderr and log_contents.
function(search project text)
  file(WRITE "${workdir}/${project}.inp" "${text}")
  configure_file("${BULK}" "${workdir}/${project}.bul" COPYONLY)
  configure_file("${CTR}" "${workdir}/${project}.ctr" COPYONLY)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
            "PATH=${path_value_escaped}"
            "CSEARCH_LEED=${leed_name}"
            "CSEARCH_RFAC=${rfac_name}"
            "${PROGRAM}" -i "${project}.inp" ${ARGN}
    WORKING_DIRECTORY "${workdir}"
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr
  )
  set(log_contents "")
  if(EXISTS "${workdir}/${project}.log")
    file(READ "${workdir}/${project}.log" log_contents)
  endif()
  set(rc "${rc}" PARENT_SCOPE)
  set(stderr "${stderr}" PARENT_SCOPE)
  set(log_contents "${log_contents}" PARENT_SCOPE)
endfunction()

# check_best(<project>): .pmin and .rmin are the geometry with the smallest sum of R factor and penalty
# of the search before. Sets par_rt and par_rf, the parameters with the smallest sum and the smallest R factor.
function(check_best project)
  string(REGEX MATCHALL "par: [-0-9.]+ rf:[^\n]* rt:[0-9.]+" lines "${log_contents}")
  set(best_rt "")
  set(best_rf "")
  foreach(line IN LISTS lines)
    string(REGEX MATCH "par: ([-0-9.]+) rf:([0-9.]+) .* rt:([0-9.]+)" line "${line}")
    if(best_rt STREQUAL "" OR CMAKE_MATCH_3 LESS best_rt)
      set(best_rt "${CMAKE_MATCH_3}")
      set(par_rt "${CMAKE_MATCH_1}")
    endif()
    if(best_rf STREQUAL "" OR CMAKE_MATCH_2 LESS best_rf)
      set(best_rf "${CMAKE_MATCH_2}")
      set(par_rf "${CMAKE_MATCH_1}")
    endif()
  endforeach()
  if(NOT rc EQUAL 0 OR par_rt STREQUAL "")
    message(FATAL_ERROR "${project}: no useful search (rc=${rc}): ${log_contents}\n${stderr}")
  endif()
  string(REPLACE "." "" expected "${par_rt}")   # in 1/1000, z = 1 + par
  math(EXPR expected "1000 + ${expected}")
  foreach(ending pmin rmin)
    file(READ "${workdir}/${project}.${ending}" best)
    if(NOT best MATCHES "po: *X_test +[-0-9.]+ +[-0-9.]+ +([0-9])[.]([0-9][0-9][0-9])")
      message(FATAL_ERROR "no atom in ${project}.${ending}: ${best}")
    endif()
    math(EXPR difference "${CMAKE_MATCH_1}${CMAKE_MATCH_2} - ${expected}")
    if(NOT difference MATCHES "^(-1|0|1)$")   # rounded differently
      message(FATAL_ERROR "z = ${CMAKE_MATCH_1}.${CMAKE_MATCH_2} in ${project}.${ending}, "
        "the smallest sum is at ${expected}/1000: ${log_contents}")
    endif()
  endforeach()
  set(par_rt "${par_rt}" PARENT_SCOPE)
  set(par_rf "${par_rf}" PARENT_SCOPE)
endfunction()

file(READ "${INPUT}" text)
search(plain "${text}" -s sx -d 0.1)
check_best(plain)

# The smallest R factor alone, at z = 1.2, is outside the range of z.
string(REGEX REPLACE "zr:[^\n]*" "zr: 0.00 1.10" limited "${text}")
foreach(step 0.1 0.03)
  search(limited "${limited}" -s sx -d ${step})
  check_best(limited)
  if(par_rt STREQUAL par_rf)
    message(FATAL_ERROR "the penalty has no effect: ${log_contents}")
  endif()
endforeach()

# Continue a finished search, whose first vertex is the best one: its files must exist also here.
file(WRITE "${workdir}/start.ver" "1 2 start\n1.0e-01 2.0e-01\n1.4e-01 4.0e-01\n")
foreach(method sx sa)
  search(continued_${method} "${text}" -s ${method} --max-iters 20 -v start.ver)
  check_best(continued_${method})
  if(NOT par_rt MATCHES "^0[.]200")
    message(FATAL_ERROR "${method}: the best saved geometry is lost, par: ${par_rt}: ${log_contents}")
  endif()
endforeach()
foreach(method po ps de)
  search(refused_${method} "${text}" -s ${method} -v start.ver)
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "cannot continue from a vertex file")
    message(FATAL_ERROR "-s ${method} -v (rc=${rc}): ${stderr}")
  endif()
endforeach()

# an R factor which is not a number, and numbers which are not complete
set(ENV{FAKE_CSEARCH_NAN} 1)
search(not_a_number "${text}" -s sx -d 0.1)
unset(ENV{FAKE_CSEARCH_NAN})
if(NOT rc EQUAL 1 OR NOT stderr MATCHES "no R factor in" OR EXISTS "${workdir}/not_a_number.pmin")
  message(FATAL_ERROR "R factor nan (rc=${rc}): ${stderr}")
endif()
foreach(atom "X_test 0.0 0.0 dr3 0.05 0.05 0.05" "X_test 0.0 0.0 1.0d0" "X_test 0.0 0.0 1.0 dr1")
  string(REGEX REPLACE "po:[^\n]*" "po: ${atom}" wrong "${text}")
  search(wrong "${wrong}" -s sx -d 0.1)
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "a number is missing or not complete [^\n]*: po: ${atom}")
    message(FATAL_ERROR "po: ${atom} (rc=${rc}): ${stderr}")
  endif()
endforeach()

# replaced(<variable> <keyword> <new line>): the input file with another line for this keyword
function(replaced var keyword line)
  string(REGEX REPLACE "(^|\n)${keyword}[^\n]*" "\\1${line}" new "${text}")
  if(new STREQUAL text)
    message(FATAL_ERROR "no line ${keyword} in ${text}")
  endif()
  set(${var} "${new}" PARENT_SCOPE)
endfunction()

# expect_stop(<message> <input text> <arguments ...>): the message, status 1, and no structure is calculated
function(expect_stop message input)
  search(stopped "${input}" ${ARGN})
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "\\*\\*\\* error [^\n]*${message}" OR EXISTS "${workdir}/stopped.res")
    message(FATAL_ERROR "expected \"${message}\" (rc=${rc}): ${stderr}\nfor the input:\n${input}")
  endif()
endfunction()

# range of z: missing, wrong
replaced(input "zr:" "")
expect_stop("the line .zr: <z_min> <z_max>. [^\n]* is missing in .stopped.inp." "${input}")
search(range "${text}" -s sx -d 0.1)
set(log_range "${log_contents}")
replaced(input "zr:" "zr: -9999 10.00")          # any number is possible
search(range "${input}" -s sx -d 0.1)
foreach(log log_range log_contents)
  string(REGEX MATCHALL "par: [^\n]* rt:[0-9.]+" ${log} "${${log}}")
endforeach()
if(NOT rc EQUAL 0 OR NOT log_contents STREQUAL log_range)
  message(FATAL_ERROR "zr: -9999 10.00 (rc=${rc}): ${log_contents} instead of ${log_range}\n${stderr}")
endif()
foreach(range "5.0" "5.0 1.0")
  replaced(input "zr:" "zr: ${range}")
  expect_stop("the smallest and the largest z are expected: zr: ${range}" "${input}")
endforeach()

# The start structure is so far outside of the range of z that no method finds it: only two structures are calculated.
replaced(input "zr:" "zr: 500.0 510.0")
foreach(method sx po ps de)
  search(far_${method} "${input}" -s ${method} --max-evals 6)
  string(REGEX MATCHALL " rf:" calculated "${log_contents}")
  list(LENGTH calculated calculated)
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "\\*\\*\\* error [^\n]*no geometry inside the limits was found [^\n]*far_${method}.inp"
      OR NOT log_contents MATCHES "=> No useful result: no geometry inside the limits was found [^\n]*\n$" OR NOT calculated EQUAL 2)
    message(FATAL_ERROR "far outside, ${method} (rc=${rc}, ${calculated} calculations): ${log_contents}\n${stderr}")
  endif()
endforeach()
# The best structure has a penalty above 1, so it is only an estimate. The structures inside of the range, which were
# calculated later, have larger R factors.
replaced(input "zr:" "zr: 3.00 10.00")
search(estimate "${input}" -s sx -d 0.1 --max-evals 30)
string(REGEX MATCHALL " rf:[^\n]* rg:0[.][0-9]+ " inside "${log_contents}")
if(NOT rc EQUAL 1 OR inside STREQUAL "" OR NOT stderr MATCHES "no geometry inside the limits was found"
    OR NOT log_contents MATCHES "no geometry inside the limits was found" OR NOT EXISTS "${workdir}/estimate.pmin")
  message(FATAL_ERROR "an estimate is the best structure (rc=${rc}): ${log_contents}\n${stderr}")
endif()
# outside, but the search finds the range
replaced(input "zr:" "zr: 1.25 10.0")
search(near "${input}" -s sx)
if(NOT rc EQUAL 0 OR log_contents MATCHES "No useful result")
  message(FATAL_ERROR "start structure near to the range of z (rc=${rc}): ${log_contents}\n${stderr}")
endif()

# atoms and coefficients of the parameters
foreach(line "1 z 1.0" "7 z 1.0")
  replaced(input "spp:" "spp: ${line}")
  expect_stop("no atom with this number [^\n]*: spp: ${line}" "${input}")
endforeach()
foreach(atom 9999999999 -1 1.5 x)
  replaced(input "spp:" "spp: ${atom} z 1.0")
  expect_stop("the number of an atom or .-. is expected first: spp: ${atom}" "${input}")
endforeach()
replaced(input "spp:" "spp: 0 1.0")
expect_stop("x, y or z is expected behind the number of the atom: spp: 0 1.0" "${input}")
replaced(input "po:" "po: X_test 0.0 0.0 1.0\npo: X_test 0.5 0.5 3.0")
search(last "${input}" -s sx --max-evals 1)      # "-" is the last atom, the first one has no line
if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "z_par:\t0.000 *\n.*z_par:\t1.000 *\n")
  message(FATAL_ERROR "spp: - with two atoms (rc=${rc}): ${log_contents} ${stderr}")
endif()
foreach(line "- z" "- z x" "- z 1.d0" "- z 1,0")
  replaced(input "spp:" "spp: ${line}")
  expect_stop("a coefficient is missing or not complete: spp: ${line}" "${input}")
endforeach()
foreach(line "0 z 1.0 0,5" "0 z 1.0 1.d0")
  string(REGEX REPLACE "spn:[^\n]*(.*)spp:[^\n]*" "spn: 2\\1spp: ${line}" input "${text}")
  expect_stop("a coefficient is missing or not complete: spp: ${line}" "${input}")
endforeach()
replaced(input "spn:" "")
expect_stop("the line .spn:. with the number of parameters is missing before this line: spp: - z 1.0" "${input}\nspn: 1\n")
expect_stop("the line .spn:. with the number of parameters is missing before this line: spp: - z 1.0" "${input}")
expect_stop("before the first line .spp:.: spn: 2" "${text}\nspn: 2\n")
foreach(line "x" "-1" "1.5" "1001" "1000000" "99999999999999999999")
  replaced(input "spn:" "spn: ${line}")
  expect_stop("the number of parameters, 1000 at most, is expected: spn: ${line}" "${input}")
endforeach()
file(READ "${workdir}/plain.pmin" plain)
foreach(line "0 z 1.0" "-\tz\t1.0\t# all" "0  z  1.0  0.5")    # the last one has too many coefficients
  replaced(input "spp:" "spp: ${line}")
  search(same "${input}" -s sx -d 0.1)
  file(READ "${workdir}/same.pmin" same)
  if(NOT rc EQUAL 0 OR NOT same STREQUAL plain)
    message(FATAL_ERROR "spp: ${line} (rc=${rc}): ${same} instead of ${plain} ${stderr}")
  endif()
endforeach()

# other lines of the search
foreach(line "X_test" "X_test 0,1" "X_test -0.1" "")
  replaced(input "rm:" "rm: ${line}")
  expect_stop("the name of the atoms and their minimum radius are expected: rm: ${line}" "${input}")
endforeach()
foreach(key sz sa)
  string(REGEX REPLACE "(^|\n)sp[np]:[^\n]*" "\\1" input "${text}")
  foreach(value 2 -1 x 0.5)
    expect_stop("0 or 1 is expected: ${key}: ${value}" "${input}${key}: ${value}\n")
  endforeach()
endforeach()

string(REGEX REPLACE "(^|\n)sp[np]:[^\n]*" "\\1" input "${text}")
foreach(lines "sz: 1\nspn: 0" "sz: 1" "sz:")     # only z: one parameter for each atom
  search(only_z "${input}${lines}\n" -s sx --max-evals 1)
  if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "\n# *1 par: 0.000 rf:")
    message(FATAL_ERROR "${lines} (rc=${rc}): ${log_contents} ${stderr}")
  endif()
endforeach()
search(only_z "${input}sz: 0\n" -s sx --max-evals 1)
if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "\n# *1 par: 0.000 0.000 0.000 rf:")
  message(FATAL_ERROR "sz: 0 (rc=${rc}): ${log_contents} ${stderr}")
endif()

# long names and lines, also with parameters which are chosen by hand
string(REPEAT "n" 255 name)
search(names "${text}po: ${name} 0. 3. 1.\nrm: ${name} 0.1\n" -s sx --max-evals 1)
file(READ "${workdir}/names.par" atoms)
if(NOT rc EQUAL 0 OR NOT atoms MATCHES "po: ${name} +0.0")
  message(FATAL_ERROR "a name with 255 characters (rc=${rc}): ${atoms} ${stderr}")
endif()
string(APPEND name "n")
string(REPEAT "1.0 " 260 long)
foreach(base "${text}" "${input}")
  foreach(line "po: ${name} 0.5 0.5 1.0" "po: ${name}${name}${name} 0.5 0.5 1.0" "rm: ${name} 0.5" "po: X_test 0.5 0.5 1.0 ${name} 0.1")
    expect_stop("a name with more than 255 characters: ${line}" "${base}${line}\n")
  endforeach()
  expect_stop("a line has more than 1023 characters: po: X_test 0.5 0.5 1.0 dr1 0.05 1.0" "${base}po: X_test 0.5 0.5 1.0 dr1 0.05 ${long}\n")
  expect_stop("a line has more than 1023 characters: spp: 0 z 1.0" "${base}spn: 1\nspp: 0 z ${long}\n")
  search(comment "${base}# ${long}\n" -s sx --max-evals 1)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "a long comment (rc=${rc}): ${stderr}")
  endif()
endforeach()

# the rotation axis: all equivalent atoms must be there, also those on an axis
string(REGEX REPLACE "(^|\n)sp[np]:[^\n]*" "\\1" symmetric "${text}")
string(APPEND symmetric "m1: 8. 0.\nm2: 0. 8.\n")
foreach(axis "5 0. 0." "7 0. 0." "0 0. 0." "3.0 0. 0." "-2 0. 0.")
  expect_stop("the rotation axis must be 1, 2, 3, 4 or 6: sr: ${axis}" "${symmetric}sr: ${axis}\n")
endforeach()
expect_stop("the position x y of the rotation axis is expected: sr: 2 1.0" "${symmetric}sr: 2 1.0\n")
expect_stop("number of atoms does not match with symmetry" "${symmetric}sr: 2 1.0 0.0\n")
# on a twofold axis, the other atom is at 0.0 4.0
string(REGEX REPLACE "(^|\n)po:[^\n]*" "\\1po: X_test 4.0 0.0 1.0" input "${symmetric}")
expect_stop("number of atoms does not match with symmetry" "${input}sr: 4 0.0 0.0\n")
search(axis_4 "${input}po: X_test 0.0 4.0 1.0\nsr: 4 0.0 0.0\n" -s sx -d 0.1)
file(READ "${workdir}/axis_4.pmin" best)
if(NOT rc EQUAL 0 OR NOT best MATCHES "po: X_test 4.000000 0.000000 1.[0-9]+ [^\n]*\npo: X_test 0.000000 4.000000 1.[0-9]+")
  message(FATAL_ERROR "atoms on a twofold axis (rc=${rc}): ${best} ${log_contents} ${stderr}")
endif()

# structure(<variable> <a1> <a2> <sr> <atoms>): input file with these lines, an atom is "name x y z"
function(structure var a1 a2 axis)
  set(new "a1: ${a1} 0.\na2: ${a2} 0.\nm1: 1. 0.\nm2: 0. 1.\nrm: X_test 0.02\nrm: Y_test 0.02\nzr: 0. 10.\n")
  if(NOT axis STREQUAL "")
    string(APPEND new "sr: ${axis}\n")
  endif()
  foreach(atom IN LISTS ARGN)
    string(APPEND new "po: ${atom}\n")
  endforeach()
  set(${var} "${new}" PARENT_SCOPE)
endfunction()
# expect_parameters(<n> <structure>): the search starts with n parameters, which are all 0
function(expect_parameters n)
  structure(input ${ARGN})
  search(axis "${input}" -s sx --max-evals 1)
  string(REPEAT " 0.000" ${n} zeros)
  if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "\n# *1 par:${zeros} rf:")
    message(FATAL_ERROR "${n} parameters expected (rc=${rc}): ${input}${log_contents} ${stderr}")
  endif()
endfunction()

# coordinates with two decimals: on a threefold axis, and an atom with its two partners
expect_parameters(2 "4.3260 2.4976" "-4.3260 2.4976" "3 0 0" "X_test 0 0 1.2" "X_test 1.44 2.50 2.00")
expect_parameters(3 "4. 0." "2. 3.4641" "3 0 0" "X_test 1.15 0.48 1." "X_test 3.01 0.75 1." "X_test -0.16 -1.23 1.")
expect_parameters(3 "4. 0." "2. 3.46" "3 0 0" "X_test 1.15 0.48 1." "X_test 3.01 0.75 1." "X_test -0.16 -1.23 1.")
# next to a twofold axis: 0.01 A is on the axis, the image at 0.02 A is too far, and two atoms need 0.06 A
expect_parameters(1 "4. 0." "1. 5." "2 0 0" "X_test 0.01 0. 1.")
expect_parameters(3 "4. 0." "1. 5." "2 0 0" "X_test 0.04 0. 1." "X_test -0.04 0. 1.")
structure(input "4. 0." "1. 5." "2 0 0" "X_test 0.02 0. 1.")
expect_stop("number of atoms does not match with symmetry .0.: the rotation axis 2 puts this atom [^\n]* at .-0.020, [-0.]+, 1.000.,"
  "${input}")
structure(input "4. 0." "1. 5." "2 0 0" "X_test 0.02 0. 1." "X_test -0.02 0. 1.")
expect_stop("the atoms 0 and 1 .[^\n]*. are at the same place" "${input}")
# partners which do not fit: place, type, height, and one partner for two atoms
foreach(partner "X_test -1.05 0. 1." "X_test -1. 0.05 1." "Y_test -1. 0. 1." "X_test -1. 0. 1.01")
  structure(input "4. 0." "1. 5." "2 0 0" "X_test 1. 0. 1." "${partner}")
  expect_stop("number of atoms does not match with symmetry .0.:" "${input}")
endforeach()
structure(input "4. 0." "1. 5." "2 0 0" "X_test 1. 0. 1." "X_test 1.07 0. 1." "X_test -1.03 0. 1.")
expect_stop("number of atoms does not match with symmetry .0.:" "${input}")
structure(input "4. 0." "1. 5." "2 0 0" "X_test 1. 0. 1." "X_test 1.07 0. 1." "X_test -1.02 0. 1.")
expect_stop("number of atoms does not match with symmetry .1.:" "${input}")

# an atom which is there twice does not replace a missing one
set(atoms "X_test 1. 0. 1.;X_test 4. 1. 1.;X_test -1. 0. 1.")
expect_parameters(3 "4. 0." "0. 4." "4 0 0" ${atoms} "X_test 0. -1. 1.")
structure(input "4. 0." "0. 4." "4 0 0" ${atoms} "X_test 4. 1. 1.")
expect_stop("the atoms 1 and 3 .\"X_test\", counted from 0. are at the same place .distance 0.000 A." "${input}")
structure(input "4. 0." "0. 4." "4 0 0" ${atoms})
expect_stop("number of atoms does not match with symmetry .0.:" "${input}")
# close to the axis one atom fits to two rotations, but it only counts once
structure(input "4. 0." "0. 4." "4 0 0" "X_test 0.028 0. 1." "X_test -0.029 0.029 1." "X_test 0. -0.055 1.")
expect_stop("number of atoms does not match with symmetry .0.:" "${input}")
# the message has the position in the cell, not the one relative to the axis
structure(input "4. 0." "0. 4." "4 1 0.5" "X_test 2. 0.5 1.")
expect_stop("with symmetry .0.: the rotation axis 4 puts this atom .counted from 0. at .1.000, 1.500, 1.000., and" "${input}")
foreach(axis "" "1 0 0" "2 0 0")
  structure(input "4. 0." "1. 5." "${axis}" "Y_test 1. 0. 1." "X_test 1. 0. 1." "X_test 2. 5. 1.03")
  expect_stop("the atoms 1 and 2 " "${input}")
endforeach()
structure(input "4. 0." "1. 5." "" "X_test 1. 0. 1." "X_test 2. 5. 1.")
expect_stop("the atoms 0 and 1 " "${input}spn: 1\nspp: 0 z 1.\nspp: 1 z 1.\n")
expect_parameters(6 "4. 0." "1. 5." "1 0 0" "X_test 1. 0. 1." "Y_test 1. 0. 1.05")
structure(input "4. 0." "8. 0." "" "X_test 1. 0. 1.")
expect_stop("the lattice vectors [^\n]* are parallel" "${input}")

# without m1 and m2 the cell is (1x1), as in the LEED programs
structure(input "4. 0." "0. 4." "2 0 0" "X_test 1. 0. 1." "X_test 3. 4. 1.")
string(REGEX REPLACE "m[12]:[^\n]*\n" "" input "${input}")
search(axis "${input}" -s sx --max-evals 1)
if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "\n# *1 par: 0.000 0.000 0.000 rf:")
  message(FATAL_ERROR "without m1 and m2 (rc=${rc}): ${log_contents} ${stderr}")
endif()

# type and range of the R factor
search(default "${text}" -s sx --max-evals 1)
file(READ "${workdir}/default.dum" used)
if(NOT used MATCHES "# -r rp -s -10.00,10.00,0.25\n")
  message(FATAL_ERROR "options of the R factor program without rft and rfr: ${used}")
endif()
foreach(type "r1 r1" "r2 R2" "rb RB" "rp rp" "rs\trs" "rs Rsmooth")
  string(REGEX MATCH "([^ \t]+)[ \t](.*)" type "${type}")
  search(rf_type "${text}rft: ${CMAKE_MATCH_2}\nrfr: 7.5\n" -s sx --max-evals 1)
  file(READ "${workdir}/rf_type.dum" used)
  if(NOT rc EQUAL 0 OR NOT used MATCHES "# -r ${CMAKE_MATCH_1} -s -7.50,7.50,0.25\n")
    message(FATAL_ERROR "rft: ${type} (rc=${rc}): ${used} ${stderr}")
  endif()
endforeach()
foreach(type "" "r" "p" "x1" "r9" "rg" "\$(touch wrong)")
  expect_stop("the type of the R factor must be r1, r2, rb, rp or rs" "${text}rft: ${type}\n")
endforeach()
# the shifts are multiples of the step 0.25 eV inside of the limit, so that 0 is one of them
foreach(range "0:0.00" "0.1:0.00" "0.24:0.00" "0.25:0.25" "0.3:0.25" "0.75:0.75" "7.6:7.50" "9.99:9.75" "1000:1000.00")
  string(REGEX MATCH "(.*):(.*)" range "${range}")
  set(expected "# -r rp -s -${CMAKE_MATCH_2},${CMAKE_MATCH_2},0.25\n")
  string(REPLACE "-0.00" "0.00" expected "${expected}")
  search(rf_range "${text}rfr: ${CMAKE_MATCH_1}\n" -s sx --max-evals 1)
  file(READ "${workdir}/rf_range.dum" used)
  if(NOT rc EQUAL 0 OR NOT used MATCHES "${expected}")
    message(FATAL_ERROR "rfr: ${range} (rc=${rc}): ${used} ${stderr}")
  endif()
endforeach()
foreach(range "" "-10" "x" "5.d0" "5eV")
  expect_stop("the largest energy shift in eV is expected: rfr: ${range}" "${text}rfr: ${range}\n")
endforeach()

# angles: they are written into the lines "it:" and "ip:" of the bulk file
search(angles "${text}sa: 1\nit: 2.0\nip: 30.0\n" -s sx -d 0.1 --max-evals 5)
file(READ "${workdir}/angles.bmin" best)
if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "z_par:\t1.000 *\n" OR NOT log_contents MATCHES " theta:[-0-9.]+ phi:[-0-9.]+ " OR NOT best MATCHES "\nip: [0-9.]+\nit: [0-9.]+\n"
    OR best MATCHES "\nip: 0.0+\nit: 0.0+\n")
  message(FATAL_ERROR "search of the angles (rc=${rc}): ${best} ${log_contents} ${stderr}")
endif()
# also more than one turn, and a negative it. A senseless number must not run forever.
foreach(angles "0:725.5:0.00:5.50" "0:-30:0.00:330.00" "-2:350:2.00:170.00" "2:360:2.00:360.00" "2:-3600:2.00:0.00"
    "5.1254:30.375:5.1254:30.375")
  string(REGEX MATCH "(.*):(.*):(.*):(.*)" angles "${angles}")
  set(expected "\nip: ${CMAKE_MATCH_4}0+\nit: ${CMAKE_MATCH_3}0+\n")
  search(turns "${text}it: ${CMAKE_MATCH_1}\nip: ${CMAKE_MATCH_2}\n" -s sx --max-evals 1)
  file(READ "${workdir}/turns.bsr" used)
  if(NOT rc EQUAL 0 OR NOT used MATCHES "${expected}")
    message(FATAL_ERROR "angles ${angles} (rc=${rc}): ${used} ${stderr}")
  endif()
endforeach()
# the same with a tab in front of the keywords and capital letters in the bulk file
file(READ "${BULK}" bulk)
set(example "${BULK}")
string(REPLACE "\nip:" "\n\t IP:" bulk "${bulk}")
string(REPLACE "\nit:" "\n\tIt:" bulk "${bulk}")
file(WRITE "${workdir}/tabs.txt" "${bulk}")
set(BULK "${workdir}/tabs.txt")
search(tabs "${text}\tit: 2.0\n \tIP: 30.0\n" -s sx --max-evals 1)
file(READ "${workdir}/tabs.bsr" used)
if(NOT rc EQUAL 0 OR NOT used MATCHES "\nip: 30.0+\nit: 2.0+\n" OR used MATCHES "\t" OR stderr MATCHES "check_input_files")
  message(FATAL_ERROR "tabs in front of the angles (rc=${rc}): ${used} ${stderr}")
endif()
# lines without a known keyword: one warning for each, in both files
file(WRITE "${workdir}/tabs.txt" "${bulk}\nix: 3\npo: X_test 0. 0. 1.\n")
search(unknown "${text}pp: X_test 0. 0. 1.\npb: X_test 0. 0. 1.\n" -s sx --max-evals 1)
string(REGEX MATCHALL "check_input_files[^\n]*" messages "${stderr}")
set(expected
  "check_input_files): unknown keyword in the file \"unknown.bul\", the line is not used: ix: 3"
  "check_input_files): an atom \"po:\" in the file \"unknown.bul\" of the bulk is not used: po: X_test 0. 0. 1."
  "check_input_files): unknown keyword in the file \"unknown.inp\", the line is not used: pp: X_test 0. 0. 1."
  "check_input_files): an atom \"pb:\" in the file \"unknown.inp\" of the overlayer is not used: pb: X_test 0. 0. 1.")
if(NOT rc EQUAL 0 OR NOT messages STREQUAL expected)
  message(FATAL_ERROR "unknown keywords (rc=${rc}): ${messages}\ninstead of ${expected}\n${stderr}")
endif()
set(BULK "${example}")

foreach(line "ip: 1e20" "ip: -1e20" "ip: 3601" "it: 90" "it: -90" "it: 1e20")
  expect_stop("the angles of incidence [^\n]* are not possible" "${text}${line}\n")
endforeach()
file(READ "${BULK}" bulk)
foreach(missing "it:" "ip:" "i[tp]:")
  string(REGEX REPLACE "\n${missing}[^\n]*" "" without "${bulk}")
  string(REGEX REPLACE "\n${missing}[^\n]*" "" without "${without}")
  file(WRITE "${workdir}/without.bul" "${without}")
  set(BULK "${workdir}/without.bul")
  expect_stop("no effect without the lines .it:. and .ip:. in .stopped.bul." "${text}sa: 1\n")
  if(NOT missing STREQUAL "ip:")
    expect_stop("no effect without the lines .it:. and .ip:. in .stopped.bul." "${text}it: 2.0\n")
  endif()
  search(no_angles "${text}it: 0.0\nip: 0\nsa: 0\n" -s sx --max-evals 1)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "normal incidence without ${missing} in the bulk file (rc=${rc}): ${stderr}")
  endif()
endforeach()
expect_stop("no effect without the lines" "${text}ip: 2.0\n")

# the log file says if a limit has ended the search
foreach(run "sx:--max-evals;4;-d;0.7:calculations .--max-evals." "sx::" "ps:--max-evals;17:calculations .--max-evals."
    "ps:--max-iters;2:iterations .--max-iters."
    "de:--max-evals;27:calculations .--max-evals."
    "de:--max-iters;2:iterations .--max-iters.")
  string(REGEX MATCH "^([a-z]+):([^:]*):(.*)$" run "${run}")
  set(method "${CMAKE_MATCH_1}")
  set(options "${CMAKE_MATCH_2}")
  set(limit "${CMAKE_MATCH_3}")
  search(limit "${text}" -s ${method} ${options})
  if(limit STREQUAL "")
    set(found_wrong "has stopped")
    set(expected "=> No. of function evaluations")
  else()
    set(found_wrong "No useful result")
    set(expected "\n=> The search has stopped at the largest number of ${limit}\n\n=> No. of")
  endif()
  if(NOT rc EQUAL 0 OR log_contents MATCHES "${found_wrong}" OR NOT log_contents MATCHES "${expected}" OR stderr MATCHES "\\*\\*\\* error")
    message(FATAL_ERROR "limit of ${run} (rc=${rc}): ${log_contents}\n${stderr}")
  endif()
endforeach()

# The limit of the simplex method counts all calculations, also those of the first simplex (4 with 3 parameters). The
# search is the same as without a limit until then, and the best structure is the result.
string(REGEX REPLACE "(^|\n)sp[np]:[^\n]*" "\\1" input "${text}")
search(all_evals "${input}" -s sx -d 0.3)
string(REGEX MATCHALL " par:[^\n]* rt:[0-9.]+" all_lines "${log_contents}")
list(LENGTH all_lines n_all)
if(NOT rc EQUAL 0 OR n_all LESS 18 OR log_contents MATCHES "has stopped")
  message(FATAL_ERROR "simplex with 3 parameters (rc=${rc}): ${log_contents} ${stderr}")
endif()
foreach(limit RANGE 1 16)
  search(few_evals "${input}" -s sx -d 0.3 --max-evals ${limit})
  string(REGEX MATCHALL " par:[^\n]* rt:[0-9.]+" lines "${log_contents}")
  set(expected "${all_lines}")
  list(SUBLIST expected 0 ${limit} expected)
  if(NOT rc EQUAL 0 OR NOT lines STREQUAL expected OR log_contents MATCHES "1000000|1e[+]30"
      OR NOT log_contents MATCHES "\n=> The search has stopped at the largest number of calculations .--max-evals.")
    message(FATAL_ERROR "simplex with --max-evals ${limit} (rc=${rc}): ${log_contents}\n${stderr}")
  endif()
  set(best "")
  foreach(line IN LISTS lines)
    string(REGEX MATCH "par: ([-0-9.]+) ([-0-9.]+) ([-0-9.]+) .* rt:([0-9.]+)" line "${line}")
    if(best STREQUAL "" OR CMAKE_MATCH_4 LESS best)
      set(best "${CMAKE_MATCH_4}")
    endif()
  endforeach()
  # the final simplex contains the best value and no other values than the calculated ones
  string(REGEX REPLACE ".*of final 3-d simplex:\n(( *[0-9]+[: ][^\n]*\n)+).*" "\\1" final "${log_contents}")
  string(REGEX MATCHALL " [0-9.]+\n" final "${final}")
  set(found 0)
  foreach(value IN LISTS final)
    string(STRIP "${value}" value)
    if(value STREQUAL best)
      set(found 1)
    endif()
    string(REPLACE "." "[.]" value "${value}")
    if(NOT log_contents MATCHES " rt:${value} ")
      message(FATAL_ERROR "--max-evals ${limit}: ${value} was not calculated: ${log_contents}")
    endif()
  endforeach()
  if(NOT found)
    message(FATAL_ERROR "--max-evals ${limit}: the best value ${best} is lost: ${log_contents}")
  endif()
endforeach()
search(few_evals "${text}" -s sx -v start.ver --max-evals 1)
string(REGEX MATCHALL " rt:[0-9.]+" lines "${log_contents}")
list(LENGTH lines n_lines)
if(NOT rc EQUAL 0 OR NOT n_lines EQUAL 1 OR NOT log_contents MATCHES "has stopped at the largest number of calc")
  message(FATAL_ERROR "continued with --max-evals 1 (rc=${rc}): ${log_contents}\n${stderr}")
endif()

# unknown options, and the help
foreach(option -z -b --max-eval -c -invalid -ssx -d0.1 -vstart.ver -hello -Version --max-evals=3)
  expect_stop("unknown option .${option}." "${text}" ${option})
endforeach()
execute_process(COMMAND "${PROGRAM}" -h WORKING_DIRECTORY "${workdir}" RESULT_VARIABLE rc OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr)
if(NOT rc EQUAL 0 OR stdout MATCHES "\n *-[bc] " OR NOT stdout MATCHES "\n *-i <inp_file>" OR stderr MATCHES "error")
  message(FATAL_ERROR "csearch -h (rc=${rc}): ${stdout}${stderr}")
endif()
execute_process(COMMAND "${PROGRAM}" --version WORKING_DIRECTORY "${workdir}" RESULT_VARIABLE rc OUTPUT_VARIABLE stdout)
if(NOT rc EQUAL 0 OR NOT stdout MATCHES "version [0-9]+[.][0-9]+")
  message(FATAL_ERROR "csearch --version (rc=${rc}): ${stdout}")
endif()
