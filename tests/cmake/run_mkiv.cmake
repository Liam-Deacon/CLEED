# Extract spot intensities from calculated LEED images with mkiv.
# Variables: PROGRAM, IMAGE (programs)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/mkiv_example")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

foreach(image "spot.100;100" "spot.101;101" "spot.102;102" "mask.tif;0")
    execute_process(COMMAND "${IMAGE}" ${image} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "cannot write ${image}")
    endif()
endforeach()
file(WRITE "${dir}/mkiv.var" "")
file(WRITE "${dir}/mkiv.inp"
     "REF_NAME spot.100\nMASK_NAME mask.tif\nNSTART 100\nNSTOP 102\nNSTEP 1\n"
     "H_CENTER 200\nV_CENTER 200\nROUTER 190\nRINNER 20\nBACKGROUND 2\nSMOOTH 0\n"
     "KP_LEN_10 2.6771\nNDOM 0\nNDESIRE 3\nr1. 0.\nr-1. 0.\nr0. 1.\n")
# indices and positions of three spots, energy of the reference image
set(spots "3\n1 0\n300 200\n0 1\n200 300\n-1 0\n100 200")
file(WRITE "${dir}/stdin.txt" "${spots}\n100.\n")

# The intensities are divided by the beam current (-b), which may be a fraction.
foreach(current 0.5 5)
    execute_process(
        COMMAND "${PROGRAM}" -b ${current}
        WORKING_DIRECTORY "${dir}"
        INPUT_FILE "${dir}/stdin.txt"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "mkiv -b ${current} failed (${code}): ${err}")
    endif()
    file(STRINGS "${dir}/mkiv.ivdat" rows REGEX "^ *10[012]\\.0 ")
    list(LENGTH rows n)
    if(NOT n EQUAL 3)
        message(FATAL_ERROR "mkiv -b ${current}: ${n} energies, expected 3")
    endif()
    list(GET rows 0 row)
    if(NOT row MATCHES "100\\.0 +([0-9]+)\\.[0-9]+ +([0-9]+)\\.")
        message(FATAL_ERROR "mkiv -b ${current}: ${row}")
    endif()
    list(APPEND strong "${CMAKE_MATCH_1}")
    list(APPEND weak "${CMAKE_MATCH_2}")
endforeach()

list(GET strong 0 s_half)
list(GET strong 1 s_five)
list(GET weak 0 w_half)
math(EXPR current_error "${s_half} - 10 * ${s_five}")
# The amplitudes are 190 and 110 (ratio 1.73). The integration area is centred on
# a whole pixel, up to one pixel beside the maximum: ratio 1.59 to 1.89.
math(EXPR ratio "1000 * ${s_half} / ${w_half}")
message(STATUS "intensities ${strong} / ${weak}, ratio ${ratio}/1000")
if(current_error LESS -10 OR current_error GREATER 10)
    message(FATAL_ERROR "intensities do not scale with the beam current: ${strong}")
endif()
if(ratio LESS 1590 OR ratio GREATER 1890)
    message(FATAL_ERROR "wrong ratio of intensities: ${ratio}/1000")
endif()

# the energy may follow in the same line; less than three spots are asked again
file(READ "${dir}/mkiv.ivdat" expected)
set(same_line "${spots} 100.\n")
set(two_spots "2\n1 0\n300 200\n0 1\n200 300\n${spots}\n100.\n")
foreach(name same_line two_spots)
    file(REMOVE "${dir}/mkiv.ivdat")
    file(WRITE "${dir}/stdin.txt" "${${name}}")
    execute_process(COMMAND "${PROGRAM}" -b 5 WORKING_DIRECTORY "${dir}"
        INPUT_FILE "${dir}/stdin.txt" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    set(result "no file")
    if(EXISTS "${dir}/mkiv.ivdat")
        file(READ "${dir}/mkiv.ivdat" result)
    endif()
    if(NOT code EQUAL 0 OR NOT result STREQUAL expected)
        message(FATAL_ERROR "${name} (${code}): ${result} ${err}")
    endif()
endforeach()

# incomplete input
set(energy "${spots}\n")
set(number "2\n1 0\n300 200\n0 1\n200 300\n")
set(many "101\n")
set(indices "3\n1 0\n300 200\n0 1\n200 300\n")
set(position "3\n1 0\n300 200\n0 1\n200 300\n-1 0\n")
set(missing "r\n100.\n")
file(WRITE "${dir}/short.pos" "3\n1. 0.\n300. 200.\n0. 1.\n200. 300.\n")
foreach(name energy number many indices position missing)
    configure_file("${dir}/short.pos" "${dir}/mkiv.pos" COPYONLY)
    file(WRITE "${dir}/stdin.txt" "${${name}}")
    execute_process(COMMAND "${PROGRAM}" -b 5 WORKING_DIRECTORY "${dir}" TIMEOUT 20
        INPUT_FILE "${dir}/stdin.txt" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 1 OR NOT err MATCHES "${name}")
        message(FATAL_ERROR "missing or wrong ${name} (${code}): ${err}")
    endif()
endforeach()
