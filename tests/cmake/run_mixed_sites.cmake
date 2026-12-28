# Mixed sites: "po: Cu_BVH*0.3+Ni_BVH*0.7 ..." has the average scattering matrix of its elements.
# Variables: SYM, NSYM, COMPARE (programs), PHASE (folder with the phase shifts)
cmake_minimum_required(VERSION 3.16)

set(dir "${CMAKE_CURRENT_BINARY_DIR}/mixed_sites")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
include("${CMAKE_CURRENT_LIST_DIR}/clean_environment.cmake")
file(COPY "${PHASE}/Cu_BVH.phs" "${PHASE}/Ni_BVH.phs" DESTINATION "${dir}")
set(ENV{CLEED_PHASE} "${dir}")
# new memory is not zero: glibc, macOS
set(ENV{MALLOC_PERTURB_} 90)
set(ENV{MallocPreScribble} 1)
file(WRITE "${dir}/small.phs" "2 2 phase shifts with less l\n2.\n 0.5 -0.3 0.2\n6.\n 0.4 -0.2 0.3\n")
file(WRITE "${dir}/other.phs" "2 4 phase shifts with more l\n2.\n 0.3 0.1 0.6 0.1 0.05\n6.\n 0.2 0.1 0.7 0.2 0.1\n")

# run(<program> <file> <bulk atom> <top atom>): code, err and curves, the lines with the intensities
function(run program name bulk top)
    file(WRITE "${dir}/${name}.bul" "a1: 1.2450 -2.1564 0.\na2: 1.2450 2.1564 0.\na3: 0. 0. -6.0990\nm1: 1 0\nm2: 0 1\n"
        "sr: 3 0. 0.\nvr: -8.\nvi: 4.\npb: ${bulk}\npb: Ni_BVH 1.2450 -0.7188 -2.0330 dr1 0.05\n"
        "pb: Ni_BVH 1.2450 0.7188 -4.0660 dr1 0.05\nei: 90.\nef: 130.\nes: 20.\nit: 0.\nip: 0.\nep: 1.e-2\nlm: 5\n")
    file(WRITE "${dir}/${name}.inp" "po: ${top}\npo: Ni_BVH 1.2450 0.7188 2.0330 dr1 0.05\n")
    file(REMOVE "${dir}/${name}.${program}")
    execute_process(COMMAND "${${program}}" -b ${name}.bul -i ${name}.inp -o ${name}.${program}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    set(curves "")
    if(EXISTS "${dir}/${name}.${program}")
        file(STRINGS "${dir}/${name}.${program}" curves REGEX "^ *[0-9]")
    endif()
    set(code "${code}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
    set(curves "${curves}" PARENT_SCOPE)
endfunction()

set(bulk "Ni_BVH 0. 0. 0. dr1 0.05")
set(xyz "1.2450 -0.7188 4.0660")

# same(<program> <first atom> <second atom> [<first bulk atom> <second bulk atom>]): digit for digit
function(same program first second)
    set(bulks "${bulk}" "${bulk}")
    if(ARGC GREATER 3)
        set(bulks "${ARGV3}" "${ARGV4}")
    endif()
    list(GET bulks 0 bulk_1)
    list(GET bulks 1 bulk_2)
    run(${program} t "${bulk_1}" "${first}")
    set(expected "${curves}")
    if(NOT code EQUAL 0 OR expected STREQUAL "")
        message(FATAL_ERROR "${program} ${first} (${code}): ${err}")
    endif()
    run(${program} t "${bulk_2}" "${second}")
    if(NOT code EQUAL 0 OR NOT curves STREQUAL expected)
        message(SEND_ERROR "${program}: ${second} (${code}): ${curves} instead of ${expected} for ${first}: ${err}")
    endif()
endfunction()

foreach(program SYM NSYM)
    # only one element
    foreach(name "Cu_BVH*1" "Cu_BVH*1.+Ni_BVH*0" "Ni_BVH*0+Cu_BVH*1.0" "Cu_BVH*0.5+Cu_BVH*0.5" "Cu_BVH*0.3+Cu_BVH*0.7"
            "Cu_BVH*0.333333+Cu_BVH*0.333333+Cu_BVH*0.333333" "vacancy*0+Cu_BVH*1")
        same(${program} "Cu_BVH ${xyz} dr1 0.06" "${name} ${xyz} dr1 0.06")
    endforeach()
    same(${program} "Cu_BVH ${xyz}" "Cu_BVH*1+Ni_BVH*0 ${xyz}")
    same(${program} "Cu_BVH ${xyz} dr3 0.03 0.04 0.05" "Cu_BVH*1+Ni_BVH*0 ${xyz} dr3 0.03/0.1 0.04/0.2 0.05/0.3 # a/b")
    same(${program} "Cu_BVH ${xyz} dmt 343 63.5 200" "Ni_BVH*0+Cu_BVH*1 ${xyz} dmt 450/343 58.7/63.5 200")
    # a vacancy has no Debye temperature and no mass
    same(${program} "Cu_BVH*0.3+vacancy*0.7 ${xyz} dmt 343 63.5 200" "vacancy*0.7+Cu_BVH*0.3 ${xyz} dmt 0/343 0/63.5 200")
    same(${program} "Cu_BVH*0.3+vacancy*0.7 ${xyz} dmt 343 63.5 200" "Cu_BVH*0.3+vacancy*0.7 ${xyz} dmt 343/0 63.5/0 200")
    # the sequence of the elements, and one vibration for all
    same(${program} "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 0.05/0.06" "Ni_BVH*0.7+Cu_BVH*0.3 ${xyz} dr1 0.06/0.05")
    same(${program} "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 0.05" "Cu_BVH*3e-1+Ni_BVH*.7 ${xyz} dr1 0.05/0.05")
    # atoms of the bulk
    same(${program} "Cu_BVH ${xyz}" "Cu_BVH ${xyz}" "Cu_BVH 0. 0. 0. dr1 0.05" "Ni_BVH*0+Cu_BVH*1 0. 0. 0. dr1 0.1/0.05")
    # an element with less l than the other one: the missing phase shifts are 0, as for ordinary atoms
    same(${program} "small ${xyz}" "small*1+other*0 ${xyz}")
    same(${program} "other ${xyz}" "small*0+other*1 ${xyz}")
    # full paths start with "/", so there are none on Windows
    if(dir MATCHES "^/")
        same(${program} "other ${xyz}" "${dir}/small.phs*0+${dir}/other.phs*1 ${xyz}")
    endif()
    # different concentrations are different sites
    run(${program} t "${bulk}" "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 0.05\npo: Cu_BVH*0.7+Ni_BVH*0.3 1.2450 -0.7188 6. dr1 0.05")
    set(expected "${curves}")
    run(${program} t "${bulk}" "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 0.05\npo: Cu_BVH*0.3+Ni_BVH*0.7 1.2450 -0.7188 6. dr1 0.05")
    if(expected STREQUAL "" OR curves STREQUAL "" OR curves STREQUAL expected)
        message(SEND_ERROR "${program}: two different mixed sites (${code}): ${curves}, ${expected}: ${err}")
    endif()
endforeach()
# different vibrations in x, y and z
same(NSYM "Cu_BVH ${xyz} nd3 0.03 0.04 0.05" "Ni_BVH*0+Cu_BVH*1 ${xyz} nd3 0.1/0.03 0.2/0.04 0.3/0.05")
same(NSYM "Cu_BVH*0.3+vacancy*0.7 ${xyz} nd3 0.03 0.04 0.05" "vacancy*0.7+Cu_BVH*0.3 ${xyz} nd3 0/0.03 0/0.04 0/0.05")

# with and without symmetry
foreach(atom "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 0.05/0.06" "vacancy*0.4+Cu_BVH*0.25+other*0.35 ${xyz} dr1 0/0.05/0.06")
    foreach(program SYM NSYM)
        run(${program} both "Cu_BVH*0.5+Ni_BVH*0.5 0. 0. 0. dr1 0.05/0.06" "${atom}")
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "${program} ${atom} (${code}): ${err}")
        endif()
    endforeach()
    execute_process(COMMAND "${COMPARE}" both.SYM both.NSYM both.bul 1e-4 WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    message(STATUS "${atom}: ${out}")
    if(NOT code EQUAL 0)
        message(SEND_ERROR "${atom}: ${err}")
    endif()
endforeach()

# errors: expect(<part of the message> <atom>)
function(expect message atom)
    run(NSYM t "${bulk}" "${atom}")
    if(NOT code EQUAL 1 OR NOT err MATCHES "${message}")
        message(SEND_ERROR "${atom} (${code}): ${err} instead of ${message}")
    endif()
endfunction()
expect("must have the sum 1, not 0.9:" "Cu_BVH*0.2+Ni_BVH*0.7 ${xyz}")
expect("must have the sum 1, not 0.99999" "Cu_BVH*0.29999+Ni_BVH*0.7 ${xyz}")
foreach(name "Cu_BVH*30%+Ni_BVH*70%" "Cu_BVH*-0.3+Ni_BVH*1.3" "Cu_BVH*0,3+Ni_BVH*0,7" "Cu_BVH*0.3+Ni_BVH" "Cu_BVH*0.3+Ni_BVH*"
        "Cu_BVH*0.3 + Ni_BVH*0.7" "Cu_BVH*0.3+" "*0.3+Ni_BVH*0.7" "Cu_BVH*nan+Ni_BVH*0.7" "Cu_BVH* 0.3" "Cu_BVH*0.3+*0.7")
    expect("in the form Cu_BVH\\*0.3\\+Ni_BVH\\*0.7|must have the sum 1, not 0.3" "${name} ${xyz}")
endforeach()
foreach(vibrations "0.05/0.06/0.07" "0.05/" "/0.05" "0.05 / 0.06" "0.05/ 0.06" "0.05 /0.06" "/")
    expect("2 numbers with \"/\" and no blanks between them are needed" "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} dr1 ${vibrations}")
endforeach()
expect("vacancy.phs.*Write vacancy\\*1 for an empty site" "vacancy ${xyz}")
expect("3 numbers with \"/\" and no blanks between them are needed" "Cu_BVH*0.3+Ni_BVH*0.4+vacancy*0.3 ${xyz} dr1 0.05/0.06")
foreach(vibrations "dr1 0.05/x" "dr1" "dr1 0,05/0,06" "dr3 0.05/0.06" "0.05/0.06" "dr1 x/0.05")
    expect("a number is missing or not complete" "Cu_BVH*0.3+Ni_BVH*0.7 ${xyz} ${vibrations}")
endforeach()
expect("a number is missing or not complete" "Cu_BVH ${xyz} dr1 0.05/0.06")
expect("could not open file .*/Nothing.phs" "Cu_BVH*0.3+Nothing*0.7 ${xyz}")
