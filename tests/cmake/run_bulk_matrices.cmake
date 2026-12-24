# cleed_sym -w saves the bulk reflection matrices, -r uses them for another
# overlayer. The results must be the same as for a complete calculation.
#
# Variables: SYM (program), INPUT, BULK, PHASE (directory), NAME,
# MIRROR: mirror line instead of the rotation
set(dir "${CMAKE_CURRENT_BINARY_DIR}/bulk_matrices_${NAME}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

file(READ "${BULK}" bulk)
string(REGEX REPLACE "\nei:[^\n]*" "\nei: 40.0" bulk "${bulk}")
string(REGEX REPLACE "\nef:[^\n]*" "\nef: 60.0" bulk "${bulk}")
string(REGEX REPLACE "\nes:[^\n]*" "\nes: 10.0" bulk "${bulk}")
if(MIRROR)
    string(REGEX REPLACE "\nsr:[^\n]*" "\nsr: 1 0. 0.\n${MIRROR}" bulk "${bulk}")
endif()
file(WRITE "${dir}/input.bul" "${bulk}")

# another overlayer: all atoms 0.1 A higher
file(READ "${INPUT}" first)
file(WRITE "${dir}/first.inp" "${first}")
set(second "")
string(REPLACE "\n" ";" lines "${first}")
foreach(line IN LISTS lines)
    if(line MATCHES "^(po: *[^ \t]+[ \t]+[^ \t]+[ \t]+[^ \t]+[ \t]+)([+-]?[0-9]+)[.]([0-9])(.*)$")
        set(start "${CMAKE_MATCH_1}")
        set(end "${CMAKE_MATCH_4}")
        math(EXPR tenth "${CMAKE_MATCH_2} * 10 + ${CMAKE_MATCH_3} + 1")
        math(EXPR integer "${tenth} / 10")
        math(EXPR tenth "${tenth} % 10")
        set(line "${start}${integer}.${tenth}${end}")
    endif()
    string(APPEND second "${line}\n")
endforeach()
file(WRITE "${dir}/second.inp" "${second}")

# run(<name> <overlayer> <options>): results in <name>, error messages in
# <name>_error, exit code in <name>_code
function(run name overlayer)
    file(REMOVE "${dir}/${name}.res")
    execute_process(
        COMMAND "${SYM}" -i ${overlayer}.inp ${ARGN} -o ${name}.res
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    # everything but the time stamp
    file(STRINGS "${dir}/${name}.res" result REGEX "^(#[^t]| *[0-9])")
    file(STRINGS "${dir}/${name}.res" rows REGEX "^ *[0-9]")
    list(LENGTH rows n)
    if(code EQUAL 0 AND NOT n EQUAL 3)
        message(FATAL_ERROR "${name}: ${n} energies, expected 3")
    endif()
    set(${name} "${result}" PARENT_SCOPE)
    set(${name}_error "${err}" PARENT_SCOPE)
    set(${name}_code "${code}" PARENT_SCOPE)
endfunction()

# expect_same(<name> <overlayer> <bulk>): -r gives the result of a complete run
function(expect_same name overlayer bulk)
    run(full ${overlayer} -b ${bulk}.bul)
    run(read ${overlayer} -b ${bulk}.bul -r bulk.pro)
    if(NOT full_code EQUAL 0 OR NOT read_code EQUAL 0)
        message(FATAL_ERROR "${name}: ${full_code} ${full_error} / ${read_code} ${read_error}")
    endif()
    if(NOT read STREQUAL full)
        message(FATAL_ERROR "${name}: ${read} instead of ${full}")
    endif()
    set(result "${full}" PARENT_SCOPE)
endfunction()

# expect_refused(<reason> <overlayer> <bulk>): the matrices do not fit
function(expect_refused reason overlayer bulk)
    run(full ${overlayer} -b ${bulk}.bul)
    run(read ${overlayer} -b ${bulk}.bul -r bulk.pro)
    if(NOT full_code EQUAL 0)
        message(FATAL_ERROR "${reason}: ${full_code} ${full_error}")
    endif()
    if(NOT read_code EQUAL 1 OR NOT read_error MATCHES "another calculation [(]${reason}[)]")
        message(FATAL_ERROR "not refused (${reason}): ${read_code} ${read_error} ${read}")
    endif()
    set(read_error "${read_error}" PARENT_SCOPE)
endfunction()

# change_bulk(<name> <regular expression> <replacement>)
function(change_bulk name old new)
    string(REGEX REPLACE "${old}" "${new}" changed "${bulk}")
    if(changed STREQUAL bulk)
        message(FATAL_ERROR "${name}: nothing changed")
    endif()
    file(WRITE "${dir}/${name}.bul" "${changed}")
endfunction()

run(save first -b input.bul -w bulk.pro)
expect_same("first overlayer" first input)
if(NOT save STREQUAL result)
    message(FATAL_ERROR "-w: ${save} instead of ${result}")
endif()
set(first_result "${result}")
expect_same("second overlayer" second input)
if(first_result STREQUAL result)
    message(FATAL_ERROR "the overlayers are the same")
endif()

change_bulk(energy "\nei: 40.0" "\nei: 50.0")
change_bulk(potential "\nvr:[^\n]*" "\nvr: -9.5")
change_bulk(accuracy "\nep:[^\n]*" "\nep: 0.02")
change_bulk(vibration "(\npb: *[^ \t\n]+[ \t]+[^ \t]+[ \t]+[^ \t]+[ \t]+[^ \t]+)[^\n]*" "\\1 dr1 0.123")
file(APPEND "${dir}/energy.bul" "\nef: 70.0\n")
expect_refused("energy" first energy)
# only the first energy is the same
change_bulk(later_energy "\nes: 10.0" "\nes: 11.0")
file(APPEND "${dir}/later_energy.bul" "\nef: 62.0\n")
expect_refused("energy" first later_energy)
file(STRINGS "${dir}/read.res" rows REGEX "^ *[0-9]")
if(NOT read_error MATCHES "for 51.00 eV" OR NOT rows MATCHES "^ *40.00 [^;]*$")
    message(FATAL_ERROR "wrong matrix for 51 eV: ${read_error} ${rows}")
endif()
expect_refused("optical potential" first potential)
expect_refused("accuracy .ep." first accuracy)
expect_refused("phase shifts or vibrations" first vibration)
if(NOT MIRROR)
    change_bulk(rotation "\nsr:[^\n]*" "\nsr: 1 0. 0.")
    expect_refused("symmetry" first rotation)

    # The beams are only equivalent at normal incidence.
    file(READ "${dir}/rotation.bul" bulk)
    change_bulk(oblique "\nit:[^\n]*" "\nit: 3.0")
    run(oblique first -b oblique.bul)
    if(NOT oblique_code EQUAL 1 OR NOT oblique_error MATCHES "only for normal incidence")
        message(FATAL_ERROR "oblique incidence: ${oblique_code} ${oblique_error}")
    endif()
endif()

# an overlayer without the mirror plane is an error with and without -r
if(MIRROR)
    string(REGEX REPLACE "(po: *[^ \t]+[ \t]+)[^ \t]+" "\\1 0.3" shifted "${first}")
    file(WRITE "${dir}/shifted.inp" "${shifted}")
    run(asymmetric shifted -b input.bul)
    if(NOT asymmetric_code EQUAL 1)
        message(FATAL_ERROR "no mirror plane: ${asymmetric_code} ${asymmetric_error}")
    endif()
endif()

# not a file saved with -w
run(missing first -b input.bul -r input.bul)
if(NOT missing_code EQUAL 1 OR NOT missing_error MATCHES "not a file with bulk matrices")
    message(FATAL_ERROR "wrong file: ${missing_code} ${missing_error}")
endif()

# Files of the version before the corrections of the vibrations must be refused: they
# begin with "CLEED bulk 1".
file(READ "${dir}/bulk.pro" mark LIMIT 13 HEX)
if(NOT mark STREQUAL "434c4545442062756c6b20320a") # CLEED bulk 2 and a line break
    message(FATAL_ERROR "beginning of the file: ${mark}")
endif()
