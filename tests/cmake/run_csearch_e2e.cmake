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
foreach(needle IN ITEMS "CSEARCH - version" "=> SIMPLEX SEARCH" "rf:")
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
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "\\*\\*\\* error [^\n]*the best structure is far outside of the limits [^\n]*far_${method}.inp"
      OR NOT log_contents MATCHES "=> No useful result: [^\n]*limits zr and rm\n$" OR NOT calculated EQUAL 2)
    message(FATAL_ERROR "far outside, ${method} (rc=${rc}, ${calculated} calculations): ${log_contents}\n${stderr}")
  endif()
endforeach()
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
expect_stop("before the first line .spp:.: spn: 1" "${input}\nspn: 1\n")
foreach(line "x" "-1" "1.5")
  replaced(input "spn:" "spn: ${line}")
  expect_stop("the number of parameters is expected: spn: ${line}" "${input}")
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
foreach(range "" "-10" "x" "5.d0" "5eV")
  expect_stop("the largest energy shift in eV is expected: rfr: ${range}" "${text}rfr: ${range}\n")
endforeach()

# angles: they are written into the lines "it:" and "ip:" of the bulk file
search(angles "${text}sa: 1\nit: 2.0\nip: 30.0\n" -s sx -d 0.1 --max-evals 5)
file(READ "${workdir}/angles.bmin" best)
if(NOT rc EQUAL 0 OR NOT log_contents MATCHES "z_par:\t1.000 *\n" OR NOT log_contents MATCHES " theta:[-0-9.]+ phi:[-0-9.]+ " OR NOT best MATCHES "\nip: [0-9.]+\nit: [0-9.]+\n"
    OR best MATCHES "\nip: 0.00\nit: 0.00\n")
  message(FATAL_ERROR "search of the angles (rc=${rc}): ${best} ${log_contents} ${stderr}")
endif()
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
  if(NOT rc EQUAL 0 OR log_contents MATCHES "${found_wrong}" OR NOT log_contents MATCHES "${expected}" OR NOT stderr STREQUAL "")
    message(FATAL_ERROR "limit of ${run} (rc=${rc}): ${log_contents}\n${stderr}")
  endif()
endforeach()

# unknown options, and the help
foreach(option -z -b --max-eval -c)
  expect_stop("unknown option .${option}." "${text}" ${option})
endforeach()
execute_process(COMMAND "${PROGRAM}" -h WORKING_DIRECTORY "${workdir}" RESULT_VARIABLE rc OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr)
if(NOT rc EQUAL 0 OR stdout MATCHES "\n *-[bc] " OR NOT stdout MATCHES "\n *-i <inp_file>" OR NOT stderr STREQUAL "")
  message(FATAL_ERROR "csearch -h (rc=${rc}): ${stdout}${stderr}")
endif()
execute_process(COMMAND "${PROGRAM}" --version WORKING_DIRECTORY "${workdir}" RESULT_VARIABLE rc OUTPUT_VARIABLE stdout)
if(NOT rc EQUAL 0 OR NOT stdout MATCHES "version [0-9]+[.][0-9]+")
  message(FATAL_ERROR "csearch --version (rc=${rc}): ${stdout}")
endif()
