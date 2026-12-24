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
