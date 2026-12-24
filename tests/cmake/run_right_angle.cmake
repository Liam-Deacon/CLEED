# One surface with a rectangular cell, turned by several angles. The beams must keep their
# names (h,k), also if the angle is not exactly 90 degrees because of rounded numbers.
#
# Variables: SYM, NSYM, COMPARE (programs), PHASE (directory)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/right_angle")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

# out = (x cos - y sin, x sin + y cos): x and y in 1/100 angstrom, cos and sin in 1/100
function(turn out x y)
    math(EXPR new_x "${x} * ${cos} - ${y} * ${sin}")
    math(EXPR new_y "${x} * ${sin} + ${y} * ${cos}")
    set(text "")
    foreach(number ${new_x} ${new_y})
        set(sign "")
        if(number LESS 0)
            set(sign "-")
            math(EXPR number "-(${number})")
        endif()
        math(EXPR number "100000 + ${number}")
        string(REGEX REPLACE "^1(.)(....)$" "${sign}\\1.\\2 " number "${number}")
        string(APPEND text "${number}")
    endforeach()
    set(${out} "${text}" PARENT_SCOPE)
endfunction()

function(run program name)
    turn(a1 300 0)
    turn(a2 0 340)
    if(ARGN)
        set(a2 ${ARGN})
    endif()
    turn(oxygen 60 90)
    file(WRITE "${dir}/${name}.bul"
        "a1: ${a1} 0.\na2: ${a2} 0.\na3: 0. 0. -2.\npb: Ni_BVH 0. 0. 0. dr1 0.05\n"
        "sr: 1 0. 0.\nvr: -10.\nvi: 4.\nei: 100.\nef: 100.\nes: 5.\nit: 0.\nip: 0.\nep: 1.e-3\nlm: 5\n")
    file(WRITE "${dir}/${name}.inp" "po: O_H2O ${oxygen} 1.6 dr1 0.05\n")
    execute_process(
        COMMAND "${${program}}" -i ${name}.inp -b ${name}.bul -o ${name}.res
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
        OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${program} ${name} failed (${code}): ${err}")
    endif()
endfunction()

function(compare what name tolerance)
    execute_process(COMMAND "${COMPARE}" reference.res ${name}.res reference.bul ${tolerance}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code
        OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(SEND_ERROR "${what}: ${out} ${err}")
    endif()
endfunction()

foreach(program SYM NSYM)
    set(cos 100)
    set(sin 0)
    run(${program} reference)
    # rounding errors in the file, up to nearly 0.001 radian
    foreach(error "0.000001;1e-4" "-0.000001;1e-4" "0.002;1e-2" "-0.002;1e-2" "0.0033;1e-2")
        list(GET error 0 x)
        list(GET error 1 tolerance)
        run(${program} turned "${x} 3.4")
        compare("${program}, a2 = (${x}, 3.4)" turned ${tolerance})
    endforeach()
    foreach(angle "60;80" "80;60" "28;96" "96;28")
        list(GET angle 0 c)
        list(GET angle 1 s)
        foreach(quadrant "${c};${s}" "-${s};${c}" "-${c};-${s}" "${s};-${c}")
            list(GET quadrant 0 cos)
            list(GET quadrant 1 sin)
            run(${program} turned)
            compare("${program}, cos = 0.${cos}, sin = 0.${sin}" turned 1e-4)
        endforeach()
    endforeach()
endforeach()
