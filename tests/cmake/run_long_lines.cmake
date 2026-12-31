# A line of a phase shift file may have any length: the same table gives the same result with short and with long lines.
# Variables: PROGRAM
cmake_minimum_required(VERSION 3.16)
get_filename_component(name "${PROGRAM}" NAME_WE)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/long_lines_${name}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${dir}")

file(WRITE "${dir}/t.bul" "c: test
a1: 1.2445 -2.1555 0.
a2: 1.2445 2.1555 0.
a3: 0. -1.4370 -2.0323
m1: 1 0
m2: 0 1
vr: -8
vi: 4
pb: Ni 0 0 0 dr1 0.0
sr: 1 0 0
ei: 70
ef: 90
es: 10
it: 0
ip: 0
ep: 1.e-3
lm: 4
")
file(WRITE "${dir}/t.inp" "c: test\npo: Ni 0 1.4370 2.0323 dr1 0.0\n")

# run(): calculate with the present Ni.phs; "result" is the result file without the time, "messages" all warnings
function(run)
    file(REMOVE "${dir}/t.res")
    execute_process(COMMAND "${PROGRAM}" -b t.bul -i t.inp -o t.res WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${name} failed (${code}): ${err}")
    endif()
    file(STRINGS "${dir}/t.res" lines)
    list(FILTER lines EXCLUDE REGEX "^#ts")
    set(result "${lines}" PARENT_SCOPE)
    string(REGEX REPLACE "[^\n]*leed_cpu_time[^\n]*\n" "" err "${err}")    # the times differ
    set(messages "${err}" PARENT_SCOPE)
endfunction()

# table(<comment> <behind the unit> <behind an energy> <between the values> <behind each value>)
function(table comment unit energy between zeros)
    set(text "#${comment}\n3 4 eV${unit}\n")
    foreach(row "30. -1.2 2.1 -0.4 0.2 0.1" "80. -1.9 1.7 -0.7 0.5 0.2" "200. -2.6 1.1 -1.1 0.9 0.4")
        separate_arguments(row UNIX_COMMAND "${row}")
        list(POP_FRONT row value)
        string(APPEND text "${value}${energy}\n")
        foreach(value IN LISTS row)
            string(APPEND text "${between}${value}${zeros}")
        endforeach()
        string(APPEND text "\n${energy}\n")                  # and a blank line
    endforeach()
    file(WRITE "${dir}/Ni.phs" "${text}")
endfunction()

table("" "" "" " " "")
run()
set(expected "${result}")
set(expected_messages "${messages}")
if(NOT expected MATCHES ";[ ]*90\\." OR messages MATCHES "phase")
    message(FATAL_ERROR "${name} with short lines: ${messages}${expected}")
endif()

# expect_same(<what is long>)
function(expect_same what)
    run()
    if(NOT result STREQUAL expected)
        message(SEND_ERROR "${name}, ${what}: the result differs from that with short lines:\n${messages}")
    elseif(NOT messages STREQUAL expected_messages)
        message(SEND_ERROR "${name}, ${what}: other messages:\n${messages}")
    endif()
endfunction()

string(REPEAT "0" 80 zeros)
table("" "" "" " " "${zeros}")                             # lines of the phase shifts with more than 255 characters
expect_same("values with many digits")
string(REPEAT " " 1000 blanks)
table("" "" "" "${blanks}" "")                             # more than 4096
expect_same("many blanks between the values")
string(REPEAT "x " 2500 words)
table("${words}" "" "" " " "")
expect_same("a long comment")
table("" " ${words}" "" " " "")
expect_same("a long first line")
string(REPEAT " " 5000 blanks)
table("" "" "${blanks}" " " "")                            # also a long blank line
expect_same("long lines of the energies")
