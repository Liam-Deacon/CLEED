# The number of threads must not change a single digit of the results.
# A race may stay undetected here: run this test with ThreadSanitizer as well.
#
# Variables: SYM, NSYM (programs), INPUT, BULK, PHASE (directory), NAME
set(dir "${CMAKE_CURRENT_BINARY_DIR}/threads_${NAME}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

file(READ "${BULK}" bulk)
string(REGEX REPLACE "\nei:[^\n]*" "\nei: 40.0" bulk "${bulk}")
string(REGEX REPLACE "\nef:[^\n]*" "\nef: 70.0" bulk "${bulk}")
string(REGEX REPLACE "\nes:[^\n]*" "\nes: 5.0" bulk "${bulk}")
set(modes SYM NSYM)
file(WRITE "${dir}/input.bul" "${bulk}")
set(ENV{CLEED_PHASE} "${PHASE}")

foreach(mode IN LISTS modes)
    foreach(threads 1 2 4)
        set(ENV{CLEED_THREADS} ${threads})
        execute_process(
            COMMAND "${${mode}}" -i "${INPUT}" -b input.bul -o ${mode}_${threads}.res
            WORKING_DIRECTORY "${dir}"
            RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        if(NOT code EQUAL 0 OR err MATCHES "error")
            message(FATAL_ERROR "${mode}, ${threads} threads: failed (${code}): ${err}")
        endif()
        if(threads GREATER 1 AND NOT err MATCHES "calculating ${threads} energies at the same time")
            message(FATAL_ERROR "${mode}: not calculated by ${threads} threads: ${err}")
        endif()
        # everything but the time stamp
        file(STRINGS "${dir}/${mode}_${threads}.res" result REGEX "^(#[^t]| *[0-9])")
        file(STRINGS "${dir}/${mode}_${threads}.res" rows REGEX "^ *[0-9]")
        list(LENGTH rows n)
        if(NOT n EQUAL 7)
            message(FATAL_ERROR "${mode}, ${threads} threads: ${n} energies, expected 7")
        endif()
        if(threads EQUAL 1)
            set(expected "${result}")
        elseif(NOT result STREQUAL expected)
            message(FATAL_ERROR "${mode}: ${threads} threads give other results than one")
        endif()
    endforeach()

    # a wrong value must not destroy the results of another run
    set(ENV{CLEED_THREADS} "many")
    file(WRITE "${dir}/wrong.res" "old results")
    execute_process(
        COMMAND "${${mode}}" -i "${INPUT}" -b input.bul -o wrong.res
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 1 OR NOT err MATCHES "CLEED_THREADS")
        message(FATAL_ERROR "${mode}: CLEED_THREADS=many is accepted (${code}): ${err}")
    endif()
    file(READ "${dir}/wrong.res" result)
    if(NOT result STREQUAL "old results")
        message(FATAL_ERROR "${mode}: CLEED_THREADS=many destroys the output file")
    endif()
endforeach()

# More than one thread finds an error: the same exit code and the same results
# of lower energies as for one thread. low: error at the first energy; late:
# after two energies (absorption which increases with the energy).
string(REGEX REPLACE "\nvr:[^\n]*" "\nvr: 0." low "${bulk}")
string(REGEX REPLACE "\nei:[^\n]*" "\nei: 1." low "${low}")
string(REGEX REPLACE "\nef:[^\n]*" "\nef: 4." low "${low}")
string(REGEX REPLACE "\nes:[^\n]*" "\nes: 1." low "${low}")
file(WRITE "${dir}/low.bul" "${low}")
set(low_rows 0)
set(cases low)
if(NAME STREQUAL "Ni111_Cu")
    string(REGEX REPLACE "\nei:[^\n]*" "\nei: 88." late "${bulk}")
    string(REGEX REPLACE "\nef:[^\n]*" "\nef: 100." late "${late}")
    string(REGEX REPLACE "\nes:[^\n]*" "\nes: 3." late "${late}")
    file(WRITE "${dir}/late.bul" "${late}\nve: -100000.\n")
    set(late_rows 2)
    list(APPEND cases late)
endif()
foreach(case IN LISTS cases)
    foreach(mode IN LISTS modes)
        foreach(threads 1 3 4)
            set(ENV{CLEED_THREADS} ${threads})
            execute_process(
                COMMAND "${${mode}}" -i "${INPUT}" -b ${case}.bul -o ${case}_${mode}_${threads}.res
                WORKING_DIRECTORY "${dir}"
                RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
            file(STRINGS "${dir}/${case}_${mode}_${threads}.res" rows REGEX "^ *[0-9]")
            list(LENGTH rows n)
            if(threads EQUAL 1)
                set(expected "${code} ${rows}")
            endif()
            if(NOT "${code} ${rows}" STREQUAL expected OR NOT code EQUAL 1 OR NOT n EQUAL ${case}_rows)
                message(FATAL_ERROR "${case}, ${mode}, ${threads} threads: ${code} ${rows} instead of ${expected}")
            endif()
        endforeach()
    endforeach()
endforeach()
