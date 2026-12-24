# Lines of atoms without vibrations, incomplete lines, and values of ep.
# Variables: PROGRAM, PHASE (folder with the phase shifts)
get_filename_component(name "${PROGRAM}" NAME_WE)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/atom_lines_${name}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")
# new memory is not zero: glibc, macOS
set(ENV{MALLOC_PERTURB_} 90)
set(ENV{MallocPreScribble} 1)

# run(<vibrations of the bulk atom> <line of the overlayer atom> <ep>)
function(run bulk_vibrations overlayer ep)
    file(WRITE "${dir}/t.bul" "c: test
a1: 1.2445 -2.1555 0.
a2: 1.2445 2.1555 0.
a3: 0. -1.4370 -2.0323
m1: 1 0
m2: 0 1
vr: -8
vi: 4
pb: Ni_BVH 0 0 0 ${bulk_vibrations}
sr: 1 0 0
ei: 70
ef: 90
es: 10
it: 0
ip: 0
ep: ${ep}
lm: 5
")
    file(WRITE "${dir}/t.inp" "c: test\npo: ${overlayer}\n")
    file(REMOVE "${dir}/t.res")
    execute_process(COMMAND "${PROGRAM}" -b t.bul -i t.inp -o t.res WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(code "${code}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
    set(curves "" PARENT_SCOPE)
    if(EXISTS "${dir}/t.res")
        file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
        set(curves "${curves}" PARENT_SCOPE)
    endif()
endfunction()

run("dr1 0.0" "Ni_BVH 0 1.4370 2.0323 dr1 0.0" 1.e-3)
set(expected "${curves}")
if(NOT code EQUAL 0 OR expected STREQUAL "")
    message(FATAL_ERROR "${name} failed (${code}): ${err}")
endif()

# no vibrations are the same as vibrations of 0
run("" "Ni_BVH 0 1.4370 2.0323" 1.e-3)
if(NOT code EQUAL 0 OR NOT curves STREQUAL expected)
    message(FATAL_ERROR "without vibrations (${code}): ${curves} instead of ${expected}: ${err}")
endif()
# a wrong keyword: 0 with a warning
run("dr1 0.0" "Ni_BVH 0 1.4370 2.0323 dr9 0.1" 1.e-3)
if(NOT code EQUAL 0 OR NOT curves STREQUAL expected OR NOT err MATCHES "Could not interpret input: dr9")
    message(FATAL_ERROR "wrong keyword (${code}): ${curves} instead of ${expected}: ${err}")
endif()

foreach(atom "Ni_BVH 0 1.4370" "Ni_BVH" "Ni_BVH 0 1.4370 dr1 0.1" "Ni_BVH 0 1,4370 2.0323")
    run("dr1 0.0" "${atom}" 1.e-3)
    if(NOT code EQUAL 1 OR NOT err MATCHES "an atom needs a phase shift file and x, y, z")
        message(FATAL_ERROR "po: ${atom} (${code}): ${err}")
    endif()
endforeach()
foreach(ep 1.d-4 1 20 0 -1.e-3)
    run("dr1 0.0" "Ni_BVH 0 1.4370 2.0323" ${ep})
    if(NOT code EQUAL 1 OR NOT err MATCHES "must be between 0 and 1")
        message(FATAL_ERROR "ep: ${ep} (${code}): ${err}")
    endif()
endforeach()
