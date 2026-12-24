# Layers which are close together. Layer doubling is inaccurate for them, so
# cleed_nsym and cleed_sym must put them into one composite layer. This cannot
# be done for the last bulk layer and the first overlayer: then there is a warning.
#
# Variables: SYM, NSYM, COMPARE (programs), PHASE (directory)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/close_layers")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

# hexagonal lattice, all atoms are on threefold axes: A (0,0), B (0,r), C (0,-r)
set(A "0. 0.")
set(B "0. 1.6")
set(C "0. -1.6")

# run(<name> <ep> <a3> <bulk atoms> <overlayer atoms>): sets code and err of both programs
function(run name ep a3 bulk overlayer)
    list(TRANSFORM bulk REPLACE "(.+)" "pb: \\1 dr1 0.05\n")
    list(TRANSFORM overlayer REPLACE "(.+)" "po: \\1 dr1 0.05\n")
    string(REPLACE ";" "" bulk "${bulk}")
    string(REPLACE ";" "" overlayer "${overlayer}")
    set(cell "a1: 2.771281 0. 0.\na2: -1.385641 2.4 0.\nm1: 1. 0.\nm2: 0. 1.\n")
    file(WRITE "${dir}/${name}.bul" "${cell}a3: ${a3}\n${bulk}sr: 3 0. 0.\nvr: -10.\nvi: 4.
ei: 60.\nef: 180.\nes: 60.\nit: 0.\nip: 0.\nep: ${ep}\nlm: 6\n")
    file(WRITE "${dir}/${name}.inp" "${cell}${overlayer}")
    foreach(program SYM NSYM)
        execute_process(
            COMMAND "${${program}}" -b ${name}.bul -i ${name}.inp -o ${name}.${program}
            WORKING_DIRECTORY "${dir}"
            RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        set(${program}_code "${code}" PARENT_SCOPE)
        set(${program}_err "${err}" PARENT_SCOPE)
    endforeach()
endfunction()

# expect(<result> <text in stderr or ""> <text which must not be in stderr or "">)
function(expect name result text no_text)
    foreach(program SYM NSYM)
        if(NOT "${${program}_code}" STREQUAL "${result}"
                OR (text AND NOT "${${program}_err}" MATCHES "${text}")
                OR (no_text AND "${${program}_err}" MATCHES "${no_text}"))
            message(FATAL_ERROR "${name}, ${program}: exit code ${${program}_code}\n${${program}_err}")
        endif()
    endforeach()
endfunction()

function(same first second tolerance)
    # the first file must have only one of several equivalent beams
    foreach(files "${first}.SYM;${second}.NSYM" "${second}.SYM;${first}.NSYM")
        execute_process(
            COMMAND "${COMPARE}" ${files} ${first}.bul ${tolerance}
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "${files} are different: ${out}${err}")
        endif()
    endforeach()
endfunction()

# Distances of 0.95 A and 1.1 A in the bulk and in the overlayer. The result must
# not depend on ep. With layer doubling between these layers the difference is 4 %
# on average, and up to 20 % for one beam.
set(bulk "Ni ${A} 0." "Ni ${B} -0.95" "Ni ${C} -2.95")
set(overlayer "Ni ${C} 2." "Ni ${A} 3.1" "O_atm ${B} 4.05")
foreach(ep 1.e-3 1.e-5)
    run(ep${ep} ${ep} "0. 0. -4.95" "${bulk}" "${overlayer}")
    expect(ep${ep} 0 "" "close|only .* above")
endforeach()
same(ep1.e-3 ep1.e-5 0.004)

# The same crystal with the border at a distance of 2 A and at 0.95 A
set(bulk "Ni ${A} 0." "Ni ${B} -0.95")
set(overlayer "Ni ${B} 2." "Ni ${A} 2.95" "O_atm ${C} 4.5")
run(wide 1.e-5 "0. 0. -2.95" "${bulk}" "${overlayer}")
expect(wide 0 "" "warning: the lowest")
set(bulk "Ni ${B} 0." "Ni ${A} -2.")
set(overlayer "Ni ${A} 0.95" "Ni ${B} 2.95" "Ni ${A} 3.9" "O_atm ${C} 5.45")
run(narrow 1.e-5 "0. 0. -2.95" "${bulk}" "${overlayer}")
expect(narrow 0 "only 0.95 A above the bulk.*overlayer file.*1.50 A" "")

# An adsorbate close to the bulk, and with the first layer of the crystal in the overlayer file
run(adsorbate 1.e-3 "${B} -2." "Ni ${A} 0." "O_atm ${B} 0.9")
expect(adsorbate 0 "only 0.90 A above the bulk" "")
run(with_first_layer 1.e-3 "${B} -2." "Ni ${A} 0." "Ni ${C} 2.;O_atm ${A} 2.9")
expect(with_first_layer 0 "" "warning: the lowest")

# Bulk with equal distances. There is no better border, so there is no warning.
foreach(distance 0.85 1.25 1.45 1.55)
    run(equal${distance} 1.e-3 "${B} -${distance}" "Ni ${A} 0." "O_atm ${B} ${distance}")
    expect(equal${distance} 0 "" "warning: the lowest")
endforeach()
run(equal0.75 1.e-3 "${B} -0.75" "Ni ${A} 0." "O_atm ${B} 0.75")
expect(equal0.75 1 "bulk atoms are too close" "")
