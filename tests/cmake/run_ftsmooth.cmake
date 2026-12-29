# Check reading, trimming, removing and offsetting data with ftsmooth.
# Variables: PROGRAM
set(dir "${CMAKE_CURRENT_BINARY_DIR}/ftsmooth_example")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

file(WRITE "${dir}/small.dat" "# title\n1 5\n2 -1\n\n3.5 7\n4 -2\n9 3\n")
set(large "")
foreach(i RANGE 1 400)
    string(APPEND large "${i} 1.0\n")
endforeach()
file(WRITE "${dir}/large.dat" "${large}")

# run(<input> <expected x values> <expected y values> <options>...)
function(run input expected_x expected_y)
    execute_process(
        COMMAND "${PROGRAM}" -i ${input} -o out.dat ${ARGN}
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "ftsmooth ${ARGN} failed (${code}): ${err}")
    endif()
    file(STRINGS "${dir}/out.dat" rows REGEX "^[^#]")
    set(x "")
    set(y "")
    foreach(row IN LISTS rows)
        separate_arguments(row)
        list(GET row 0 first)
        list(GET row 1 second)
        list(APPEND x "${first}")
        list(APPEND y "${second}")
    endforeach()
    if(expected_x MATCHES "^count:(.*)")
        list(LENGTH rows n)
        if(NOT n EQUAL CMAKE_MATCH_1)
            message(FATAL_ERROR "ftsmooth ${ARGN}: ${n} points, expected ${CMAKE_MATCH_1}")
        endif()
    elseif(NOT "${x}" STREQUAL "${expected_x}" OR NOT "${y}" STREQUAL "${expected_y}")
        message(FATAL_ERROR "ftsmooth ${ARGN}: got ${x} / ${y}")
    endif()
endfunction()

run(small.dat "1.000000e+00;2.000000e+00;3.500000e+00;4.000000e+00;9.000000e+00"
              "5.000000e+00;-1.000000e+00;7.000000e+00;-2.000000e+00;3.000000e+00")
run(small.dat "1.000000e+00;3.500000e+00;9.000000e+00"
              "5.000000e+00;7.000000e+00;3.000000e+00" -d)
run(small.dat "2.000000e+00;3.500000e+00;9.000000e+00"
              "-1.000000e+00;7.000000e+00;3.000000e+00" -r "1.5:3.5,8:*")
run(small.dat "1.000000e+00;2.000000e+00"
              "5.000000e+00;-1.000000e+00" -r "*:2")
run(small.dat "1.000000e+00;2.000000e+00;3.500000e+00;4.000000e+00;9.000000e+00"
              "7.000000e+00;1.000000e+00;9.000000e+00;0.000000e+00;5.000000e+00" -y)
run(small.dat "1.000000e+00;2.000000e+00;3.500000e+00;4.000000e+00;9.000000e+00"
              "6.500000e+00;5.000000e-01;8.500000e+00;-5.000000e-01;4.500000e+00" -y 1.5)
run(large.dat count:400 "")
run(large.dat count:400 "" -m s)

# a symmetric peak stays symmetric: the last step is an average over five points, which needs the values before this step
set(peak "")
foreach(i RANGE 1 41)
    math(EXPR distance "${i} - 21")
    if(distance EQUAL 0)
        string(APPEND peak "${i} 100000\n")
    else()
        string(APPEND peak "${i} 0\n")
    endif()
endforeach()
file(WRITE "${dir}/peak.dat" "${peak}")
run(peak.dat count:41 "" -m s)
file(STRINGS "${dir}/out.dat" rows REGEX "^[^#]")
foreach(distance RANGE 1 5)
    foreach(side "-" "+")
        math(EXPR i "20 ${side} ${distance}")
        list(GET rows ${i} row)
        string(REGEX REPLACE "^[^ ]+ +" "" value "${row}")
        string(REGEX MATCH "^(-?)([0-9])[.]([0-9][0-9][0-9]).*e([-+][0-9]+)" unused "${value}")
        set(digits${side} "${CMAKE_MATCH_1}${CMAKE_MATCH_2}${CMAKE_MATCH_3}")
        set(exponent${side} "${CMAKE_MATCH_4}")
    endforeach()
    math(EXPR difference "${digits-} - ${digits+}")
    if(NOT exponent- STREQUAL exponent+ OR NOT difference MATCHES "^-?[0-3]$")       # less than 0.3 %, before up to 20 %
        message(FATAL_ERROR "smoothed peak, ${distance} steps from its top: ${digits-}${exponent-} and ${digits+}${exponent+}")
    endif()
endforeach()

# comments longer than the line buffer do not swallow data
string(REPEAT "x" 127 long)
file(WRITE "${dir}/comment.dat" "#${long}\n1 10\n#${long}${long}${long}\n2 20\n")
run(comment.dat "1.000000e+00;2.000000e+00" "1.000000e+01;2.000000e+01")
# rows may be longer than the line buffer
string(REPEAT " " 300 blanks)
file(WRITE "${dir}/wide.dat" "\n1 10\n${blanks}2${blanks}20\n3 30")
run(wide.dat "1.000000e+00;2.000000e+00;3.000000e+00"
             "1.000000e+01;2.000000e+01;3.000000e+01")
