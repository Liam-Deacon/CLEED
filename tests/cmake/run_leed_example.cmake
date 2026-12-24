# Run cleed_sym and cleed_nsym on an example for two energies. Both must
# return one complete row of finite numbers per energy, and the beams listed
# by both programs must have the same intensities.
#
# Variables: SYM, NSYM, COMPARE (programs), INPUT, BULK, PHASE (directory), NAME
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/leed_example_${NAME}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

file(READ "${BULK}" bulk)
foreach(field_value "ei:40.0" "ef:50.0" "es:10.0")
    string(REPLACE ":" ";" pair "${field_value}")
    list(GET pair 0 field)
    list(GET pair 1 value)
    string(REGEX REPLACE "\n${field}:[^\n]*" "\n${field}: ${value}" bulk "${bulk}")
endforeach()
file(WRITE "${dir}/input.bul" "${bulk}")
set(ENV{CLEED_PHASE} "${PHASE}")

foreach(mode SYM NSYM)
    execute_process(
        COMMAND "${${mode}}" -i "${INPUT}" -b input.bul -o ${mode}.res
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code
        OUTPUT_QUIET
        ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${mode} failed (${code}): ${err}")
    endif()
    file(STRINGS "${dir}/${mode}.res" ${mode}_beams REGEX "^#bi ")
    file(STRINGS "${dir}/${mode}.res" ${mode}_count REGEX "^#en 2 ")
    file(STRINGS "${dir}/${mode}.res" ${mode}_rows REGEX "^ *[0-9]")
    list(LENGTH ${mode}_beams n_beams)
    list(LENGTH ${mode}_count n_count)
    list(LENGTH ${mode}_rows n_rows)
    if(n_beams EQUAL 0 OR NOT n_count EQUAL 1 OR NOT n_rows EQUAL 2)
        message(FATAL_ERROR "${mode}: ${n_beams} beams, ${n_rows} rows (expected 2)")
    endif()
    foreach(row IN LISTS ${mode}_rows)
        string(REGEX MATCHALL "[^ ]+" values "${row}")
        list(LENGTH values n_values)
        math(EXPR expected "${n_beams} + 1")
        if(NOT n_values EQUAL expected OR row MATCHES "nan|inf")
            message(FATAL_ERROR "${mode}: incomplete row: ${row}")
        endif()
    endforeach()
endforeach()

# Without symmetry, equivalent beams differ by slightly more than 2e-4 of the
# strongest beam (Ni111_Cu).
execute_process(
    COMMAND "${COMPARE}" SYM.res NSYM.res input.bul 2e-4 3e-4
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code
    ERROR_VARIABLE err)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "cleed_sym and cleed_nsym differ: ${err}")
endif()
