# Optional: csearch --candidate-phases with the real program phsh and cleed_nsym, for an invented surface of Cu on
# Ni(111). Skipped unless the environment variable CLEED_TEST_PHSH is the path of phsh. The "measured" curves are
# calculated here for a height of 2.033 A, the search starts 0.1 A higher and its second corner leads into an overlap.
#   -DPROGRAM, -DLEED, -DRFAC: csearch, cleed_nsym and crfac

set(phsh "$ENV{CLEED_TEST_PHSH}")
if(phsh STREQUAL "")
    message("SKIPPED: set CLEED_TEST_PHSH to the Rust program phsh, which is not released")
    return()
endif()
include("${CMAKE_CURRENT_LIST_DIR}/clean_environment.cmake")

set(dir "${CMAKE_CURRENT_BINARY_DIR}/csearch-phsh")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
file(WRITE "${dir}/p.bul" "c: Ni(111)\na1: 1.2450 -2.1564 0.0\na2: 1.2450 2.1564 0.0\na3: 0.0 0.0 -6.0990\n"
    "m1: 1. 0.\nm2: 0. 1.\nvr: -8.00\nvi: 4.00\n"
    "pb: Ni_BULK 0.0 0.0 0.0 dr3 0.025 0.025 0.025\npb: Ni_BULK 1.2450 -0.7188 -2.0330 dr3 0.025 0.025 0.025\n"
    "pb: Ni_BULK 1.2450 0.7188 -4.0660 dr3 0.025 0.025 0.025\n"
    "ei: 70.\nef: 190.1\nes: 4.\nit: 0.\nip: 0.\nep: 1.e-2\nlm: 8\n")
set(over "a1: 1.2450 -2.1564 0.0\na2: 1.2450 2.1564 0.0\nm1: 1. 0.\nm2: 0. 1.\n"
    "po: Cu_TOP 1.2450 0.7188 HEIGHT dr3 0.032 0.032 0.032\nzr: 1.60 3.00\nsz: 1\nsr: 3 0.0 0.0\n")
string(CONCAT over ${over})
string(REPLACE "HEIGHT" "2.0330" measured "${over}")
string(REPLACE "HEIGHT" "2.1330" start "${over}")
file(WRITE "${dir}/a.par" "${measured}")
file(WRITE "${dir}/p.inp" "${start}")
file(WRITE "${dir}/atoms.json"
    "{\"v\":1,\"atoms\":{\"Ni_BULK\":{\"element\":\"Ni\",\"radius_A\":1.15},\"Cu_TOP\":{\"element\":\"Cu\",\"radius_A\":1.17}}}")

set(ENV{PHSH_PLAN} "${dir}/plan.json")
set(ENV{PHASESHIFTS_LEED} "${LEED}")
set(ENV{CSEARCH_LEED} "${phsh}")
set(ENV{CSEARCH_RFAC} "${RFAC}")

function(run)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${ARGN}: ${rc} ${err}")
    endif()
endfunction()

run("${phsh}" seal --atoms atoms.json -b p.bul -i p.inp -o plan.json)
run("${phsh}" -b p.bul -i a.par -o a.res)

# the measured curves: the columns of the beams (1,0), (0,1) and (1,1) of the result
file(STRINGS "${dir}/a.res" lines)
set(beams "")
set(control "")
foreach(line IN LISTS lines)
    if(line MATCHES "^#bi +[0-9]+ +([-0-9]+)[.0]* +([-0-9]+)")
        list(APPEND beams "${CMAKE_MATCH_1},${CMAKE_MATCH_2}")
    endif()
endforeach()
set(number 0)
foreach(beam "1,0" "0,1" "1,1")
    math(EXPR number "${number} + 1")
    list(FIND beams "${beam}" column)
    if(column LESS 0)
        message(FATAL_ERROR "no beam ${beam} in a.res: ${beams}")
    endif()
    math(EXPR column "${column} + 1")
    set(curve "")
    foreach(line IN LISTS lines)
        if(NOT line MATCHES "^#")
            string(REGEX MATCHALL "[^ ]+" words "${line}")
            list(GET words 0 energy)
            list(GET words ${column} intensity)
            string(APPEND curve "${energy} ${intensity}\n")
        endif()
    endforeach()
    file(WRITE "${dir}/beam${number}.txt" "${curve}")
    string(REPLACE "," ".00," pair "${beam}")
    string(APPEND control "ef=beam${number}.txt:ti=(${pair}.00):id=0${number}:wt=1.\n")
endforeach()
file(WRITE "${dir}/p.ctr" "${control}")

run("${PROGRAM}" -i p.inp --candidate-phases -d 0.4 --max-evals 60)
file(READ "${dir}/p.log" log)
file(READ "${dir}/p.pmin" best)
if(NOT log MATCHES "forbidden: overlap" OR NOT log MATCHES "=> Evaluations: [0-9]+, forbidden by limits: 0, ")
    message(FATAL_ERROR "no forbidden structure: ${log}")
endif()
if(NOT best MATCHES "po: Cu_TOP [^ ]+ [^ ]+ 2[.]0(2[89]|3[0-8])")
    message(FATAL_ERROR "the height is not 2.033 +- 0.005: ${best}")
endif()
message("${best}")
