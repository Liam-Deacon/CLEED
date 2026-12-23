# The shift between bulk unit cells (a3) and the symmetry of the bulk.
# Every case is a lattice with one atom per unit cell, given by a3, the
# superstructure and symmetry lines. OK: cleed_sym must agree with cleed_nsym
# for the reference a3. ERROR: cleed_sym must refuse the input.
#
# Variables: SYM, NSYM, COMPARE (programs), PHASE (directory)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/bulk_stacking")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

set(cell "a1: 1.9162240 -3.3189974 0.\na2: 1.9162240 3.3189974 0.\n")
set(fcc "0. 2.2126649 -3.1291807")
set(1x1 "m1: 1. 0.\nm2: 0. 1.\n")
set(2x2 "m1: 2. 0.\nm2: 0. 2.\n")
set(r3 "m1: 2. 1.\nm2: -1. 1.\n")

# run(<program> <name> <a3> <superstructure> <symmetry lines>)
function(run program name a3 super symmetry)
    file(WRITE "${dir}/${name}.bul" "${cell}a3: ${a3}\n${super}${symmetry}"
        "vr: -10.\nvi: 4.\npb: Si 0. 0. 0. dr3 0.05 0.05 0.05\n"
        "ei: 40.\nef: 40.\nes: 5.\nit: 0.\nip: 0.\nep: 1.e-3\nlm: 5\n")
    file(WRITE "${dir}/${name}.inp" "${cell}${super}"
        "po: Si 0. 0. 2.35 dr3 0.05 0.05 0.05\n")
    execute_process(
        COMMAND "${${program}}" -i ${name}.inp -b ${name}.bul -o ${name}.res
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
        OUTPUT_QUIET ERROR_VARIABLE err)
    set(code "${code}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()

function(check expected name a3 super symmetry reference)
    run(SYM ${name} "${a3}" "${super}" "${symmetry}")
    if(expected STREQUAL "ERROR")
        if(NOT code EQUAL 1 OR NOT err MATCHES "shift between bulk unit cells")
            message(FATAL_ERROR "${name} was not refused (${code}): ${err}")
        endif()
        return()
    endif()
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${name} failed (${code}): ${err}")
    endif()
    run(NSYM ${name}_ref "${reference}" "${super}" "")
    execute_process(COMMAND "${COMPARE}" ${name}.res ${name}_ref.res ${name}.bul 2e-4
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${name} differs from cleed_nsym: ${err}")
    endif()
endfunction()

set(rot3 "sr: 3 0. 0.\n")
check(OK no_symmetry "${fcc}" "${1x1}" "sr: 1 0. 0.\n" "${fcc}")
check(OK rotation "${fcc}" "${1x1}" "${rot3}" "${fcc}")
# the comparison must notice two exchanged beams, (-1,0) and (-1,1). They have
# the same length but the symmetry does not connect them.
file(READ "${dir}/rotation_ref.res" result)
string(REGEX REPLACE "(\n *40[.]00 [^ ]+) ([^ ]+) ([^ ]+)" "\\1 \\3 \\2" exchanged "${result}")
string(REGEX REPLACE "(\n *40[.]00 [^ ]+) [^ ]+" "\\1 nan" invalid "${result}")
foreach(name exchanged invalid)
    file(WRITE "${dir}/${name}.res" "${${name}}")
    execute_process(COMMAND "${COMPARE}" rotation.res ${name}.res rotation.bul 2e-4
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if("${${name}}" STREQUAL result OR NOT code EQUAL 1 OR NOT err MATCHES "no equivalent beam")
        message(FATAL_ERROR "${name} beams are accepted (${code}): ${err}")
    endif()
endforeach()
check(OK mirror "${fcc}" "${1x1}" "sr: 1 0. 0.\nsm: 0. 1.\n" "${fcc}")
# the same lattice: a3 pointing upwards, or longer by a1
check(OK upwards "0. -2.2126649 3.1291807" "${1x1}" "${rot3}" "${fcc}")
check(OK longer "1.9162240 -1.1063325 -3.1291807" "${1x1}" "${rot3}" "${fcc}")
# only some of the equivalent shifts have the symmetry of the superstructure
check(OK 2x2 "${fcc}" "${2x2}" "${rot3}" "${fcc}")
# r3xr3 on fcc(111) has threefold symmetry, but the shift of the primitive cell
# does not transform into itself with the r3xr3 cell. cleed_sym cannot use this
# description. It must refuse it, and calculate the same crystal with three
# layers and a3 perpendicular to the surface.
check(ERROR r3xr3 "${fcc}" "${r3}" "${rot3}" "")
set(layers "pb: Si 0. 2.2126649 -3.1291807 dr3 0.05 0.05 0.05\n"
           "pb: Si 0. -2.2126649 -6.2583614 dr3 0.05 0.05 0.05\n")
string(CONCAT layers ${layers})
check(OK r3xr3_layers "0. 0. -9.3875421" "${r3}" "${rot3}${layers}" "${fcc}")
# bridge site: neither the rotation nor the mirror plane
set(bridge "0.9581120 -1.6594987 -3.1291807")
check(ERROR bridge_rotation "${bridge}" "${1x1}" "${rot3}" "")
check(ERROR bridge_mirror "${bridge}" "${1x1}" "sr: 1 0. 0.\nsm: 0. 1.\n" "")
