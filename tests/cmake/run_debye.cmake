# The program debye with ARGUMENTS and INPUT, both separated by "|".
# EXPECTED is the beginning of the displacement or "error".
cmake_minimum_required(VERSION 3.16)

string(REPLACE "|" "\n" input "${INPUT}")
string(RANDOM LENGTH 12 random)
set(file "${CMAKE_CURRENT_BINARY_DIR}/debye_${random}.txt")
file(WRITE "${file}" "${input}\n")
string(REPLACE "|" "' '" arguments "'${ARGUMENTS}'")
if(ARGUMENTS STREQUAL "")
    set(arguments "")
endif()
separate_arguments(arguments UNIX_COMMAND "${arguments}")
execute_process(COMMAND "${PROGRAM}" ${arguments} INPUT_FILE "${file}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 20)
file(REMOVE "${file}")

if(EXPECTED STREQUAL "error")
    if(NOT code EQUAL 1 OR NOT err MATCHES "error \\(debye\\)" OR NOT out STREQUAL "")
        message(FATAL_ERROR "result '${code}' instead of an error message: ${out}${err}")
    endif()
elseif(NOT code EQUAL 0 OR NOT err STREQUAL "" OR NOT "${out}" MATCHES "(^|: )${EXPECTED}[0-9]*\n$")
    message(FATAL_ERROR "result '${code}': '${out}${err}' instead of ${EXPECTED}")
endif()
