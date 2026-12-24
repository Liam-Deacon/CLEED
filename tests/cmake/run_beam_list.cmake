# Beams at oblique incidence. A beam leaves the crystal if |k + g|^2 < 2 E, with the
# parallel component k of the incoming wave vector. The intensities must not depend
# on the range of energies or on the description of the lattice.
#
# Variables: NSYM (program), PHASE (directory), FAST_MATH (built with -ffast-math)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/beam_list")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

# Distance between the layers
set(distance 2.)

# calculate(name a2 m1 m2 first last theta ep [step]): intensities at the first energy in
# <name>_<beam>, beams in <name>_all, those with an intensity in <name>_open
function(calculate name a2 m1 m2 first last theta ep)
    set(step 20.)
    if(ARGC GREATER 8)
        set(step ${ARGV8})
    endif()
    set(cell "a1: 3. 0. 0.\na2: ${a2}\n")
    set(super "m1: ${m1}\nm2: ${m2}\n")
    file(WRITE "${dir}/${name}.inp" "${cell}${super}po: Ni 0. 0. ${distance} dr1 0.05\n")
    file(WRITE "${dir}/${name}.bul" "${cell}a3: 1.5 1.5 -${distance}\n${super}pb: Ni 0. 0. 0. dr1 0.05\n"
        "sr: 1 0. 0.\nvr: -10.\nvi: 4.\nei: ${first}\nef: ${last}\nes: ${step}\n"
        "it: ${theta}\nip: 0.\nep: ${ep}\nlm: 5\n")
    execute_process(COMMAND "${NSYM}" -i ${name}.inp -b ${name}.bul -o ${name}.res
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "cleed_nsym failed (${code}): ${err}")
    endif()
    file(STRINGS "${dir}/${name}.res" rows REGEX "^ *[0-9]")
    list(GET rows 0 row)
    string(REGEX MATCHALL "[^ ]+" row "${row}")
    list(REMOVE_AT row 0)
    set(all "")
    set(open "")
    file(STRINGS "${dir}/${name}.res" lines REGEX "^#bi")
    foreach(line IN LISTS lines)
        string(REGEX REPLACE "^#bi +[0-9]+ +(-?[0-9.]+) +(-?[0-9.]+) .*$" "\\1,\\2" beam "${line}")
        string(REGEX REPLACE "[.]?0+(,|$)" "\\1" beam "${beam}")
        list(POP_FRONT row value)
        list(APPEND all "${beam}")
        if(NOT value MATCHES "^0[.]0+e")
            list(APPEND open "${beam}")
        endif()
        set("${name}_${beam}" "${value}" PARENT_SCOPE)
    endforeach()
    list(SORT all)
    list(SORT open)
    set("${name}_all" "${all}" PARENT_SCOPE)
    set("${name}_open" "${open}" PARENT_SCOPE)
endfunction()

# the same intensities for all beams of <name>
function(compare name other)
    list(LENGTH ${name}_open n)
    message(STATUS "${name}, ${other}: ${n} beams")
    if(NOT "${${name}_open}" STREQUAL "${${other}_open}")
        message(SEND_ERROR "${name}: ${${name}_open}\n${other}: ${${other}_open}")
    endif()
    foreach(beam IN LISTS ${name}_open)
        if(NOT "${${name}_${beam}}" STREQUAL "${${other}_${beam}}")
            message(SEND_ERROR "${name}, ${other}: beam ${beam}: ${${name}_${beam}} and ${${other}_${beam}}")
        endif()
    endforeach()
endfunction()

# expect(name beams): the beams which leave the crystal, counted separately
function(expect name beams)
    list(SORT beams)
    if(NOT "${${name}_open}" STREQUAL "${beams}")
        message(SEND_ERROR "${name}: beams ${${name}_open}\ninstead of ${beams}")
    endif()
endfunction()

set(square "0. 3. 0.")

calculate(e50 "${square}" "1. 0." "0. 1." 50. 50. 30. 1.e-4)
expect(e50 "-2,-1;-2,0;-2,1;-1,-1;-1,0;-1,1;0,-1;0,0;0,1")
calculate(e70 "${square}" "1. 0." "0. 1." 70. 70. 30. 1.e-4)
expect(e70 "-3,0;-2,-1;-2,0;-2,1;-1,-2;-1,-1;-1,0;-1,1;-1,2;0,-1;0,0;0,1;1,0")
calculate(e50to70 "${square}" "1. 0." "0. 1." 50. 70. 30. 1.e-4)
compare(e50 e50to70)

# A search for the angle needs beams which are only possible at other angles.
calculate(a50 "${square}" "1. 0." "0. 1." 50. 50. 75. 1.e-2)
foreach(beam "1,0" "1,1" "1,-1")
    if(NOT beam IN_LIST e50_all OR NOT beam IN_LIST a50_all)
        message(SEND_ERROR "beam ${beam} is not in the list")
    endif()
endforeach()

# Near grazing incidence, some beams are needed at the first or at the last energy only.
calculate(g50 "${square}" "1. 0." "0. 1." 50. 50. 75. 1.e-4)
calculate(g50to70 "${square}" "1. 0." "0. 1." 50. 70. 75. 1.e-4)
compare(g50 g50to70)
calculate(k140 "${square}" "1. 0." "0. 1." 140. 140. 45. 1.e-2)
calculate(k140to180 "${square}" "1. 0." "0. 1." 140. 180. 45. 1.e-2)
compare(k140 k140to180)
set(distance 1.)
calculate(d20 "${square}" "1. 0." "0. 1." 20. 20. 75. 1.e-3)
calculate(d20to60 "${square}" "1. 0." "0. 1." 20. 60. 75. 1.e-3)
compare(d20 d20to60)
set(distance 2.)

# The last energy can be a little above ef: 66.86 instead of 66.84.
calculate(t84 "${square}" "1. 0." "0. 1." 46.86 66.84 75. 1.e-4)
calculate(t86 "${square}" "1. 0." "0. 1." 46.86 66.86 75. 1.e-4)
if(NOT "${t84_all}" STREQUAL "${t86_all}")
    message(SEND_ERROR "ef: 66.84: ${t84_all}\nef: 66.86: ${t86_all}")
endif()

# The cutoff ep was chosen such that beams are exactly at the limit for 50 eV.
# With -ffast-math (MinSizeRel), the rounding at the limit is not defined.
if(NOT FAST_MATH)
    calculate(l50 "${square}" "1. 0." "0. 1." 45. 50. 0. 0.06844734570101274 0.5)
    calculate(l501 "${square}" "1. 0." "0. 1." 45. 50.1 0. 0.06844734570101274 0.5)
    file(STRINGS "${dir}/l50.res" l50 REGEX "^ *50[.]00 ")
    file(STRINGS "${dir}/l501.res" l501 REGEX "^ *50[.]00 ")
    if(NOT l50 STREQUAL l501)
        message(SEND_ERROR "50 eV: ${l50}\n${l501}")
    endif()
endif()

# the same superstructure with other vectors: m1 + 3 m2 instead of m1
calculate(s0 "${square}" "1. 0." "0. 2." 50. 50. 0. 1.e-2)
calculate(s6 "${square}" "1. 6." "0. 2." 50. 50. 0. 1.e-2)
expect(s0 "-1,-1;-1,-0.5;-1,0;-1,0.5;-1,1;0,-1.5;0,-1;0,-0.5;0,0;0,0.5;0,1;0,1.5;1,-1;1,-0.5;1,0;1,0.5;1,1")
compare(s0 s6)
# much longer vectors than necessary must not take longer
calculate(s60000 "${square}" "1. 0." "60000. 2." 50. 50. 0. 1.e-2)
calculate(s201 "${square}" "201. 2." "200. 2." 50. 50. 0. 1.e-2)
compare(s0 s60000)
compare(s0 s201)
calculate(r4 "${square}" "1. -4." "0. 10." 22. 22. 0. 1.e-2)
calculate(r6 "${square}" "1. 6." "0. 10." 22. 22. 0. 1.e-2)
compare(r4 r6)

# the same lattice with a2 - 3 a1 instead of a2: beam (h,k) is called (h,k-3h)
calculate(b0 "${square}" "1. 0." "0. 1." 75. 75. 70. 1.e-2)
calculate(b3 "-9. 3. 0." "1. 0." "0. 1." 75. 75. 70. 1.e-2)
set(b0_renamed_open "")
foreach(beam IN LISTS b0_open)
    string(REPLACE "," ";" hk "${beam}")
    list(GET hk 0 h)
    list(GET hk 1 k)
    math(EXPR k "${k} - 3 * ${h}")
    list(APPEND b0_renamed_open "${h},${k}")
    set("b0_renamed_${h},${k}" "${b0_${beam}}")
endforeach()
list(SORT b0_renamed_open)
compare(b0_renamed b3)
