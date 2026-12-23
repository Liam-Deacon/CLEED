# One crystal, described in two ways: a (2x1) overlayer on a bulk with the small
# unit cell, and the same with the (2x1) cell also for the bulk. In the first
# case the program calculates the bulk separately for the beams with integer and
# with half order indices, in the second case for all beams together. The layers
# of the bulk contain two atoms with nearly the same height. cleed_sym is only
# for normal incidence.
#
# Variables: SYM, NSYM, COMPARE (programs), PHASE (directory)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/bulk_cells")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

set(vib "dr1 0.05\n")
set(small "a1: 3. 0. 0.\na2: 0. 3.4 0.\na3: 0. 0. -3.2\n")
set(large "a1: 6. 0. 0.\na2: 0. 3.4 0.\na3: 0. 0. -3.2\n")
set(atoms "pb: Ni 0. 0. 0. ${vib}pb: Cu 1.3 1.6 -0.3 ${vib}")
set(copies "pb: Ni 3. 0. 0. ${vib}pb: Cu 4.3 1.6 -0.3 ${vib}")
set(over "po: O_H2O 0.4 0.3 1.6 ${vib}")

foreach(angle 0. 10.)
    set(programs NSYM)
    if(angle STREQUAL "0.")
        set(programs SYM NSYM)
    endif()
    set(par "sr: 1 0. 0.\nvr: -10.\nvi: 4.\nei: 60.\nef: 60.\nes: 5.\nit: ${angle}\nip: 20.\nep: 1.e-5\nlm: 5\n")
    file(WRITE "${dir}/small.bul" "${small}m1: 2. 0.\nm2: 0. 1.\n${atoms}${par}")
    file(WRITE "${dir}/small.inp" "${small}m1: 2. 0.\nm2: 0. 1.\n${over}")
    file(WRITE "${dir}/large.bul" "${large}m1: 1. 0.\nm2: 0. 1.\n${atoms}${copies}${par}")
    file(WRITE "${dir}/large.inp" "${large}m1: 1. 0.\nm2: 0. 1.\n${over}")
    foreach(program IN LISTS programs)
        foreach(name small large)
            execute_process(
                COMMAND "${${program}}" -i ${name}.inp -b ${name}.bul -o ${name}.res
                WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
                OUTPUT_QUIET ERROR_VARIABLE err)
            if(NOT code EQUAL 0)
                message(FATAL_ERROR "${program} ${name} failed (${code}): ${err}")
            endif()
        endforeach()
        # the first index of the large cell is twice that of the small one
        file(READ "${dir}/large.res" result)
        foreach(h RANGE 0 20)
            math(EXPR whole "${h} / 2")
            math(EXPR half "(${h} % 2) * 5")
            string(REGEX REPLACE "(\n#bi [0-9]+ +-?)${h}[.]0+ " "\\1half_${whole}.${half} " result "${result}")
        endforeach()
        string(REPLACE "half_" "" result "${result}")
        file(WRITE "${dir}/large.res" "${result}")
        execute_process(COMMAND "${COMPARE}" small.res large.res small.bul 1e-5
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
            OUTPUT_VARIABLE out ERROR_VARIABLE err)
        message(STATUS "${program}, ${angle} degrees: ${out}")
        if(NOT code EQUAL 0)
            message(SEND_ERROR "${program}, ${angle} degrees: the two descriptions differ: ${err}")
        endif()
    endforeach()
endforeach()
