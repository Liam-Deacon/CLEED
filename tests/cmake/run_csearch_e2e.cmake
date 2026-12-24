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
# parameters(<variable>): all parameters in the log file of the search before, a list
function(parameters variable)
  string(REGEX MATCHALL "par: [-0-9.]+" values "${log_contents}")
  string(REPLACE "par: " "" values "${values}")
  set(${variable} "${values}" PARENT_SCOPE)
endfunction()

# Simulated annealing: exact number of calculations, first step, the best point of all, seed, continue from a vertex.
foreach(run 1 2 3)
  set(seed 7)
  if(run EQUAL 3)
    set(seed 8)
  endif()
  search(annealing "${text}" -s sa -d 0.05 --max-evals 40 --seed ${seed})
  parameters(par_${run})
endforeach()
list(LENGTH par_1 number)
list(GET par_1 0 first)
list(GET par_1 1 second)
if(NOT number EQUAL 40 OR NOT log_contents MATCHES "function evaluations in sr_sa: +40\n")
  message(FATAL_ERROR "annealing: ${number} instead of 40 evaluations: ${log_contents}")
endif()
if(NOT first STREQUAL "0.000" OR NOT second MATCHES "^-?0[.]050$")
  message(FATAL_ERROR "annealing: the search starts with ${first} ${second}")
endif()
if(NOT par_1 STREQUAL par_2 OR par_1 STREQUAL par_3)
  message(FATAL_ERROR "annealing: wrong effect of the seed: ${par_1} / ${par_2} / ${par_3}")
endif()
string(REGEX MATCH "First temperature: ([0-9.]+)" line "${log_contents}")
if(NOT CMAKE_MATCH_1 GREATER 0.001 OR NOT CMAKE_MATCH_1 LESS 0.1)
  message(FATAL_ERROR "annealing: wrong first temperature: ${log_contents}")
endif()
if(NOT log_contents MATCHES "Best parameter set:\n0[.]((19|20)[0-9])" OR NOT log_contents MATCHES "rmin = 0[.]100[01]")
  message(FATAL_ERROR "annealing: the minimum at 0.2 was not found: ${log_contents}")
endif()
string(REGEX MATCH "Best parameter set:\n0[.]([0-9][0-9][0-9])" line "${log_contents}")
set(best "${CMAKE_MATCH_1}")
foreach(ending pmin rmin)   # z = 1 + parameter
  file(READ "${workdir}/annealing.${ending}" saved)
  string(REGEX MATCH "po: *X_test +[-0-9.]+ +[-0-9.]+ +1[.]([0-9][0-9][0-9])" line "${saved}")
  math(EXPR difference "1${CMAKE_MATCH_1} - 1${best}")
  if(NOT difference MATCHES "^(-1|0|1)$")
    message(FATAL_ERROR "annealing: annealing.${ending} is not the best structure: ${saved} ${log_contents}")
  endif()
endforeach()

search(annealing "${text}" -s sa -d 4 --max-evals 10)
if(NOT log_contents MATCHES "First temperature: 0[.]2000\n")
  message(FATAL_ERROR "annealing: no limit of the first temperature: ${log_contents}")
endif()

# one evaluation at each of the 30 temperatures, after the start and four other ones
search(annealing "${text}" -s sa --max-iters 1)
parameters(values)
list(LENGTH values number)
if(NOT rc EQUAL 0 OR NOT number EQUAL 35)
  message(FATAL_ERROR "annealing --max-iters 1: ${number} evaluations (rc=${rc}): ${log_contents}")
endif()

file(WRITE "${workdir}/start.ver" "1 2 start\n9.0e-01 7.0e-01\n1.4e-01 4.0e-01\n")
search(annealing "${text}" -s sa --max-evals 1 -v start.ver)
parameters(values)
if(NOT rc EQUAL 0 OR NOT values STREQUAL "0.400" OR log_contents MATCHES "First temperature")
  message(FATAL_ERROR "annealing does not start from the best vertex (rc=${rc}): ${log_contents}")
endif()
# a vertex without a value is never the best one
foreach(vertices "1.4e-01 4.0e-01\nnan 7.0e-01" "nan 7.0e-01\n1.4e-01 4.0e-01")
  file(WRITE "${workdir}/start.ver" "1 2 start\n${vertices}\n")
  search(annealing "${text}" -s sa --max-evals 1 -v start.ver)
  parameters(values)
  if(NOT rc EQUAL 0 OR NOT values STREQUAL "0.400")
    message(FATAL_ERROR "annealing starts from a vertex without a value (rc=${rc}): ${log_contents}")
  endif()
endforeach()
file(WRITE "${workdir}/empty.ver" "")
file(WRITE "${workdir}/comments.ver" "# comment\n# 1 2 start\n")
foreach(file empty.ver comments.ver)
  foreach(method sx sa)
    search(empty_${method} "${text}" -s ${method} --max-evals 1 -v ${file})
    if(NOT rc EQUAL 1 OR NOT stderr MATCHES "error [^\n]*\"${file}\" is empty")
      message(FATAL_ERROR "${method} with ${file} (rc=${rc}): ${stderr}")
    endif()
  endforeach()
endforeach()
file(WRITE "${workdir}/wrong.ver" "1 2 start\n9.0e-01 7.0e-01\n")
foreach(file wrong.ver missing.ver)
  search(annealing "${text}" -s sa --max-evals 1 -v ${file})
  if(NOT rc EQUAL 1 OR NOT stderr MATCHES "error [^\n]*${file}")
    message(FATAL_ERROR "annealing with ${file} (rc=${rc}): ${stderr}")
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
