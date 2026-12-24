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

file(COPY_FILE "${INPUT}" "${inp_dst}")
file(COPY_FILE "${BULK}" "${bul_dst}")
file(COPY_FILE "${CTR}" "${ctr_dst}")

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

# The best geometry (.pmin) has the smallest sum of R factor and penalty. Here the smallest R factor
# alone, at z = 1.2, is outside the range of z.
set(limited "${OUT_BASENAME}_limited")
file(READ "${INPUT}" text)
string(REGEX REPLACE "zr:[^\n]*" "zr: 0.00 1.10" text "${text}")
file(WRITE "${workdir}/${limited}.inp" "${text}")
file(COPY_FILE "${BULK}" "${workdir}/${limited}.bul")
file(COPY_FILE "${CTR}" "${workdir}/${limited}.ctr")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
          "PATH=${path_value_escaped}"
          "CSEARCH_LEED=${leed_name}"
          "CSEARCH_RFAC=${rfac_name}"
          "${PROGRAM}" -i "${limited}.inp" -s sx -d 0.1
  WORKING_DIRECTORY "${workdir}"
  RESULT_VARIABLE rc
  OUTPUT_VARIABLE stdout
  ERROR_VARIABLE stderr
)
file(READ "${workdir}/${limited}.log" log_contents)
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
file(READ "${workdir}/${limited}.pmin" pmin)
if(NOT rc EQUAL 0 OR par_rt STREQUAL par_rf OR
   NOT pmin MATCHES "po: *X_test +[-0-9.]+ +[-0-9.]+ +([0-9])[.]([0-9][0-9][0-9])")
  message(FATAL_ERROR "no useful search (rc=${rc}), par ${par_rt} and ${par_rf}: ${log_contents}\n${pmin}")
endif()
set(z "${CMAKE_MATCH_1}${CMAKE_MATCH_2}")
string(REPLACE "." "" expected "${par_rt}")   # in 1/1000, z = 1 + par
math(EXPR expected "1000 + ${expected}")
math(EXPR difference "${z} - ${expected}")
if(NOT difference MATCHES "^(-1|0|1)$")   # rounded differently
  message(FATAL_ERROR "z = ${z}/1000 in .pmin, the smallest sum is at ${expected}/1000: ${log_contents}")
endif()
