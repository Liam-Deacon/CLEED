# Two atoms of one layer on a rectangular lattice (4 x 3 A). cleed_sym must
# refuse mirror planes which do not move each atom to an atom of the same type.
#
# Variables: SYM (program), PHASE (directory)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/mirror_planes")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

# model(<name> <mirror planes> <first atom> <second atom>)
function(model name planes first second)
    file(WRITE "${dir}/${name}.bul" "c: Ni
a1: 4. 0. 0.
a2: 0. 3. 0.
a3: 0. 0. -2.5
m1: 1. 0.
m2: 0. 1.
${planes}
vr: -8.
vi: 4.
pb: Ni_BVH 0. 0. 0. dr1 0.04
ei: 40.
ef: 40.
es: 10.
it: 0.
ip: 0.
ep: 0.01
lm: 7
")
    file(WRITE "${dir}/${name}.inp" "a1: 4. 0. 0.
a2: 0. 3. 0.
m1: 1. 0.
m2: 0. 1.
po: ${first} dr1 0.04
po: ${second} dr1 0.04
rm: Ni_BVH 0.9
rm: Cu_BVH 0.9
")
    file(REMOVE "${dir}/${name}.res")
    execute_process(
        COMMAND "${SYM}" -b ${name}.bul -i ${name}.inp -o ${name}.res
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    set(code "${code}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
    set(row "")
    if(code EQUAL 0)
        file(STRINGS "${dir}/${name}.res" row REGEX "^ *40")
    endif()
    set(row "${row}" PARENT_SCOPE)
endfunction()

function(expect_error name plane)
    model(${name} ${ARGN})
    if(NOT code EQUAL 1 OR NOT err MATCHES "atoms in layer 0 do not have mirror plane ${plane}")
        message(FATAL_ERROR "${name}: exit code ${code} ${err} ${row}")
    endif()
endfunction()

set(left "sm: 0. 1.")
set(both "sm: 1. 0.\nsm: 0. 1.")
model(symmetric "${left}" "Ni_BVH 1. 0.4 2.5" "Ni_BVH -1. 0.4 2.5")
if(NOT code EQUAL 0 OR row STREQUAL "")
    message(FATAL_ERROR "symmetric: exit code ${code} ${err}")
endif()
model(two_planes "${both}" "Ni_BVH 1. 0. 2.5" "Ni_BVH -1. 0. 2.5")
if(NOT code EQUAL 0 OR row STREQUAL "")
    message(FATAL_ERROR "two planes: exit code ${code} ${err}")
endif()
expect_error(height 1 "${left}" "Ni_BVH 1. 0.4 2.5" "Ni_BVH -1. 0.4 2.9")
expect_error(position 1 "${left}" "Ni_BVH 1. 0.4 2.5" "Ni_BVH -1. 0.5 2.5")
expect_error(type 1 "${left}" "Ni_BVH 1. 0.4 2.5" "Cu_BVH -1. 0.4 2.5")
expect_error(first_plane 1 "${both}" "Ni_BVH 1. 0.4 2.5" "Ni_BVH -1. 0.4 2.5")
