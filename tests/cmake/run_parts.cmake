# Option -p k/n: all parts together must give the same energies, digit for digit,
# as the complete calculation.
#
# Variables: SYM, NSYM, CLEED, CRFAC (programs), INPUT, BULK, PHASE (directory), NAME
set(dir "${CMAKE_CURRENT_BINARY_DIR}/parts_${NAME}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

# 9 energies. The exact values of the energies are tested in test_leed_energies.c.
file(READ "${BULK}" bulk)
string(REGEX REPLACE "\nei:[^\n]*" "\nei: 40.1" bulk "${bulk}")
string(REGEX REPLACE "\nef:[^\n]*" "\nef: 66.0" bulk "${bulk}")
string(REGEX REPLACE "\nes:[^\n]*" "\nes: 3.2" bulk "${bulk}")
file(WRITE "${dir}/input.bul" "${bulk}")
set(ENV{CLEED_PHASE} "${PHASE}")

macro(run program)
    execute_process(COMMAND "${${program}}" -i "${INPUT}" -b input.bul ${ARGN}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
endmacro()

# everything but the time: header (comments) and rows (energies)
macro(read_result file)
    file(STRINGS "${dir}/${file}" header REGEX "^#[^t]")
    file(STRINGS "${dir}/${file}" rows REGEX "^ *[0-9]")
    list(LENGTH rows n_rows)
endmacro()

foreach(program SYM NSYM)
    run(${program} -o all.res)
    read_result(all.res)
    if(NOT code EQUAL 0 OR NOT n_rows EQUAL 9)
        message(FATAL_ERROR "${program}: ${code}, ${n_rows} energies: ${err}")
    endif()
    set(all_header "${header}")
    set(all_rows "${rows}")

    # more parts than energies: the last parts have no energies
    foreach(parts 1 2 4 9 11)
        foreach(threads 1 3)
            set(ENV{CLEED_THREADS} ${threads})
            foreach(part RANGE 1 ${parts})
                run(${program} -o part.res -p ${part}/${parts})
                read_result(part.res)
                if(NOT code EQUAL 0 OR err MATCHES "error" OR NOT header STREQUAL all_header)
                    message(FATAL_ERROR "${program} -p ${part}/${parts}: ${code} ${header} ${err}")
                endif()
                set(expected "")
                math(EXPR first "${part} - 1")
                if(first LESS 9)
                    foreach(i RANGE ${first} 8 ${parts})
                        list(GET all_rows ${i} row)
                        list(APPEND expected "${row}")
                    endforeach()
                endif()
                if(NOT "${rows}" STREQUAL "${expected}")
                    message(FATAL_ERROR "${program} -p ${part}/${parts}, ${threads} threads: '${rows}' instead of '${expected}'")
                endif()
            endforeach()
        endforeach()
        unset(ENV{CLEED_THREADS})
    endforeach()

    # a wrong value is an error and must not destroy an old file
    foreach(value 0/2 3/2 1 1/ /2 1/0 -1/2 1/-2 1/2x x1/2 1/2/3 "1 /2" 1/ 12345/12345 1.0/2 "")
        file(WRITE "${dir}/old.res" "old results")
        execute_process(COMMAND "${${program}}" -i "${INPUT}" -b input.bul -o old.res -p "${value}"
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        file(READ "${dir}/old.res" text)
        if(NOT code EQUAL 1 OR NOT err MATCHES "-p" OR NOT text STREQUAL "old results")
            message(FATAL_ERROR "${program} -p '${value}': ${code} '${text}' ${err}")
        endif()
    endforeach()
endforeach()

# the matrices of cleed_sym belong to all energies
foreach(option -r -w)
    foreach(value 1/1 1/2)
        run(SYM -o x.res -p ${value} ${option} x.pro)
        if(NOT code EQUAL 1 OR NOT err MATCHES "option -p is not possible" OR EXISTS "${dir}/x.pro")
            message(FATAL_ERROR "cleed_sym ${option} -p ${value}: ${code} ${err}")
        endif()
    endforeach()
endforeach()

# the common program: the value of -p is not one of its own options
run(CLEED --nsym -o part.res -p 2/4)
read_result(part.res)
list(GET all_rows 1 5 expected)
if(NOT code EQUAL 0 OR NOT "${rows}" STREQUAL "${expected}")
    message(FATAL_ERROR "cleed --nsym -p 2/4: ${code} '${rows}' instead of '${expected}': ${err}")
endif()

# crfac must not use a part as if it were the complete result
file(WRITE "${dir}/one.fsm" "40.1 1.\n43.3 2.\n46.5 1.\n49.7 3.\n52.9 1.\n56.1 2.\n")
file(WRITE "${dir}/one.ctr" "ef=one.fsm:ti=(1.0,0.0):id=01:wt=1.\n")
execute_process(COMMAND "${CRFAC}" -c one.ctr -t part.res WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(code EQUAL 0 OR NOT err MATCHES "numbers of energies do not match")
    message(FATAL_ERROR "crfac accepts a part of the energies: ${code} ${out} ${err}")
endif()
