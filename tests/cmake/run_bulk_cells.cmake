# One crystal, described in two ways: a (2x1) overlayer on a bulk with the small
# unit cell, and the same with the (2x1) cell also for the bulk. In the first
# case the program calculates the bulk separately for the beams with integer and
# with half order indices, in the second case for all beams together.
#
# Cases:
#   two_atoms: the layers of the bulk contain two atoms with nearly the same height.
#   nd3:       one atom with different vibrations in each direction. The small cell
#              then has layers with one atom, which are calculated in another way
#              than the layers with two atoms of the large cell.
# cleed_sym is only for normal incidence and vibrations which are equal in all
# directions.
#
# Variables: SYM, NSYM, COMPARE (programs), PHASE (directory)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/bulk_cells")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

set(small "a1: 3. 0. 0.\na2: 0. 3.4 0.\na3: 0. 0. -3.2\n")
set(large "a1: 6. 0. 0.\na2: 0. 3.4 0.\na3: 0. 0. -3.2\n")
set(two_atoms "pb: Ni 0. 0. 0. dr1 0.05\npb: Cu 1.3 1.6 -0.3 dr1 0.05\n")
set(two_atoms_copy "pb: Ni 3. 0. 0. dr1 0.05\npb: Cu 4.3 1.6 -0.3 dr1 0.05\n")
set(nd3 "pb: Ni 0. 0. 0. nd3 0.05 0.1 0.15\n")
set(nd3_copy "pb: Ni 3. 0. 0. nd3 0.05 0.1 0.15\n")

function(run program name)
    execute_process(
        COMMAND "${${program}}" -i ${name}.inp -b ${name}.bul -o ${name}.res
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
        OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${program} ${name} failed (${code}): ${err}")
    endif()
endfunction()

function(compare what file1 file2 tolerance)
    execute_process(COMMAND "${COMPARE}" ${file1}.res ${file2}.res small.bul ${tolerance}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
        OUTPUT_VARIABLE out ERROR_VARIABLE err)
    message(STATUS "${what}: ${out}")
    if(NOT code EQUAL 0)
        message(SEND_ERROR "${what}: ${err}")
    endif()
endfunction()

foreach(run "two_atoms;0." "two_atoms;10." "nd3;0." "nd3;10.")
    list(GET run 0 case)
    list(GET run 1 angle)
    set(programs NSYM)
    if(run STREQUAL "two_atoms;0.")
        set(programs SYM NSYM)
    endif()
    set(par "sr: 1 0. 0.\nvr: -10.\nvi: 4.\nei: 60.\nef: 60.\nes: 5.\nit: ${angle}\nip: 20.\nep: 1.e-5\nlm: 6\n")
    set(over "po: O_H2O 0.4 0.3 1.6 dr1 0.05\n")
    file(WRITE "${dir}/small.bul" "${small}m1: 2. 0.\nm2: 0. 1.\n${${case}}${par}")
    file(WRITE "${dir}/small.inp" "${small}m1: 2. 0.\nm2: 0. 1.\n${over}")
    file(WRITE "${dir}/large.bul" "${large}m1: 1. 0.\nm2: 0. 1.\n${${case}}${${case}_copy}${par}")
    file(WRITE "${dir}/large.inp" "${large}m1: 1. 0.\nm2: 0. 1.\n${over}")
    foreach(program IN LISTS programs)
        run(${program} small)
        run(${program} large)
        # the first index of the large cell is twice that of the small one
        file(READ "${dir}/large.res" result)
        foreach(h RANGE 0 20)
            math(EXPR whole "${h} / 2")
            math(EXPR half "(${h} % 2) * 5")
            string(REGEX REPLACE "(\n#bi [0-9]+ +-?)${h}[.]0+ " "\\1half_${whole}.${half} " result "${result}")
        endforeach()
        string(REPLACE "half_" "" result "${result}")
        file(WRITE "${dir}/large.res" "${result}")
        compare("${program}, ${case}, ${angle} degrees" small large 1e-5)
    endforeach()
endforeach()

# nd3 with equal vibrations must give the same as dr3, also if only some atoms of
# a layer have nd3, and for any order of the atoms. Without vibrations there is
# no error of the expansion for large angular momenta.
set(dr3_dr3 "dr3;dr3")
set(nd3_nd3 "nd3;nd3")
set(dr3_nd3 "dr3;nd3")
foreach(name dr3_dr3 nd3_nd3 dr3_nd3)
    list(GET ${name} 0 first)
    list(GET ${name} 1 others)
    set(atom_0 "po: Cu 1.5 1.7 1.4 ${first} 0. 0. 0.\n")
    set(atom_1 "po: Ni 0.1 0. 1.8 ${others} 0. 0. 0.\n")
    set(atom_2 "po: Ni 3. 0.2 1.8 ${others} 0. 0. 0.\n")
    foreach(order 012 021 102 120 201 210)
        string(REGEX REPLACE "(.)(.)(.)" "atom_\\1;atom_\\2;atom_\\3" atoms "${order}")
        set(input "${small}m1: 2. 0.\nm2: 0. 1.\n")
        foreach(atom IN LISTS atoms)
            string(APPEND input "${${atom}}")
        endforeach()
        file(WRITE "${dir}/${name}_${order}.inp" "${input}")
        file(WRITE "${dir}/${name}_${order}.bul"
            "${small}m1: 2. 0.\nm2: 0. 1.\npb: Ni 0. 0. 0. ${others} 0. 0. 0.\n${par}")
        run(NSYM ${name}_${order})
        compare("${name}, order ${order}" dr3_dr3_012 ${name}_${order} 1e-5)
    endforeach()
endforeach()
