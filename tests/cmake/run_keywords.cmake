# Keywords with capital letters, behind tabs, and wrong ones.
# Variables: PROGRAM (cleed_nsym or cleed_sym), PHASE (folder with the phase shifts), MODELS (example files),
# PIPES (true if the program can read a pipe, which is not the case with Node)
get_filename_component(name "${PROGRAM}" NAME_WE)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/keywords_${name}")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")
set(ENV{CLEED_PHASE} "${PHASE}")

if(name STREQUAL "cleed_sym")      # normal incidence only
    set(angles "it: 0\nip: 0\n")
else()
    set(angles "it: 10\nip: 30\n")
endif()
set(bul "c: test
a1: 1.2445 -2.1555 0.
a2: 1.2445 2.1555 0.
a3: 0. -1.4370 -2.0323
m1: 1 0
m2: 0 1
vr: -8
vi: 4
ve: 0.3
pb: Ni_BVH 0 0 0 dr1 0.05
sr: 1 0 0
ei: 70
ef: 78
es: 4
ep: 1.e-3
lm: 5
${angles}")
set(inp "c: test\npo: O_atm 0 0 1.6 dr1 0.05\npo: Ni_BVH 0 1.4370 2.0323 dr1 0.05\n")

# run(<text of the bulk file> <text of the overlayer file>): sets err and curves
function(run bul_text inp_text)
    file(WRITE "${dir}/t.bul" "${bul_text}")
    file(WRITE "${dir}/t.inp" "${inp_text}")
    file(REMOVE "${dir}/t.res")
    execute_process(COMMAND "${PROGRAM}" -b t.bul -i t.inp -o t.res WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "exit code ${code} with\n${bul_text}\n${inp_text}\n${err}")
    endif()
    file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
    set(err "${err}" PARENT_SCOPE)
    set(curves "${curves}" PARENT_SCOPE)
endfunction()

run("${bul}" "${inp}")
set(expected "${curves}")
if(NOT expected OR err MATCHES "check_input_files")
    message(FATAL_ERROR "${curves}\n${err}")
endif()

# capital letters, tabs, keywords of other programs, and other text: the same result without a warning.
# "ipt:" (caoi_leed) is not "ip:"
string(REGEX REPLACE "(^|\n)([a-z0-9]+):" "\\1 \t\\2:" tabs "${bul}")
string(REGEX REPLACE "(^|\n)([a-z0-9]+):" "\\1 \t\\2:" tabs_inp "${inp}")
string(TOUPPER "${bul}" capitals)
string(REPLACE "NI_BVH" "Ni_BVH" capitals "${capitals}")
string(REPLACE "DR1" "dr1" capitals "${capitals}")
string(REPLACE "po:" "PO:" capitals_inp "${inp}")
set(others "# zz: 1\nrm: 3\nzr: 1 2\nsz: 0\nsa: 0\nspn: 1\nspp: 1 1\nrft: 1\nrfr: 1\nil: 1\nnl: 1\nuc: 1\nComment: 5\ncopper\n   \n\n")
foreach(case tabs capitals others)
    if(case STREQUAL "tabs")
        run("${tabs}" "${tabs_inp}")
    elseif(case STREQUAL "capitals")
        run("${capitals}" "${capitals_inp}")
    else()
        run("${bul}es: 4\nipt: 5. 25. 35.\n${others}" "${inp}${others}")
    endif()
    if(NOT curves STREQUAL expected OR err MATCHES "check_input_files")
        message(FATAL_ERROR "${case}: ${curves}\ninstead of ${expected}\n${err}")
    endif()
endforeach()

# check_warnings(<file> <kind of warning> <line> ...): exactly these warnings, once for each line
function(check_warnings file kind)
    set(expected_messages "")
    foreach(line ${ARGN})
        if(kind STREQUAL "unknown")
            list(APPEND expected_messages "unknown keyword in the file \"${file}\", the line is not used: ${line}")
        elseif(kind STREQUAL "wrong file")
            string(SUBSTRING "${line}" 0 3 key)
            list(APPEND expected_messages
                "the keyword \"${key}\" in the file \"${file}\" of the overlayer is not used: ${line}")
        else()
            string(SUBSTRING "${line}" 0 3 key)
            list(APPEND expected_messages
                "an atom \"${key}\" in the file \"${file}\" of the ${kind} is not used: ${line}")
        endif()
    endforeach()
    string(REGEX MATCHALL "warning \\(check_input_files\\): [^\n]*" messages "${err}")
    string(REPLACE "warning (check_input_files): " "" messages "${messages}")
    if(NOT messages STREQUAL expected_messages)
        message(FATAL_ERROR "${messages}\ninstead of\n${expected_messages}\n${err}")
    endif()
endfunction()

# Lines without a known keyword and a colon never change the result. "vrx:" divided the potential once more by the factor of its unit.
foreach(line "EX: 80" "E" "vrx: -8" "l: 9" "Reference: 2" "ppoo: Cu_BVH 0 0 6." "eix: 60" "eiii: 60" "eiiiiiiiiii: 60"
             ": 3" "70 80" "rm Ni_BVH 1.1" "poo: Cu_BVH 0 0 6." "pbb: Cu_BVH 0 0 6.")
    run("${bul}${line}" "${inp}")
    check_warnings("t.bul" "unknown" "${line}")
    if(NOT curves STREQUAL expected)
        message(FATAL_ERROR "${line} changes the result:\n${curves}\ninstead of\n${expected}")
    endif()
    run("${bul}" "${inp}${line}\n")
    check_warnings("t.inp" "unknown" "${line}")
endforeach()

# a parameter or an atom is missing
foreach(change "lm: 5=lx: 5" "m1: 1 0=mm: 1 0" "ve: 0.3=v: 0.3" "ip: =ipp: ")
    string(REGEX MATCH "^(.*)=(.*)$" unused "${change}")
    string(REPLACE "${CMAKE_MATCH_1}" "${CMAKE_MATCH_2}" wrong "${bul}")
    set(new "${CMAKE_MATCH_2}")
    run("${wrong}" "${inp}")
    string(REGEX MATCH "${new}[^\n]*" line "${wrong}")
    check_warnings("t.bul" "unknown" "${line}")
endforeach()
set(atom "O_atm 0 0 1.6 dr1 0.05")
string(REPLACE "po: ${atom}" "pp: ${atom}" wrong "${inp}")
run("${bul}" "${wrong}")
check_warnings("t.inp" "unknown" "pp: ${atom}")
if(curves STREQUAL expected)
    message(FATAL_ERROR "the atom behind pp: is not missing")
endif()

# atoms in the wrong file, but not if one file has everything
string(REPLACE "po: ${atom}" "pb: ${atom}" wrong "${inp}")
run("${bul}" "${wrong}")
check_warnings("t.inp" "overlayer" "pb: ${atom}")
run("${bul}PO: ${atom}\n" "${inp}")
check_warnings("t.bul" "bulk" "PO: ${atom}")
# keywords of the bulk file in the overlayer file, which only the bulk file can change
foreach(line "ei: 74" "EF: 74" "es: 1" " \tep: 1.e-1" "lm: 3" "Ve: 9" "vi: 9" "vr: -20")
    run("${bul}" "${inp}${line}\n")
    string(STRIP "${line}" line)
    check_warnings("t.inp" "wrong file" "${line}")
    if(NOT curves STREQUAL expected)
        message(FATAL_ERROR "${line} in the overlayer file changes the result")
    endif()
endforeach()
file(WRITE "${dir}/one.inp" "${bul}${inp}lx: 5\n")
execute_process(COMMAND "${PROGRAM}" -i one.inp -o t.res WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
check_warnings("one.inp" "unknown" "lx: 5")
if(NOT code EQUAL 0 OR NOT curves STREQUAL expected)
    message(FATAL_ERROR "one file: ${code}\n${curves}\n${err}")
endif()

# expect_stop(<message> <text of the bulk file> <text of the overlayer file>)
function(expect_stop message bul_text inp_text)
    file(WRITE "${dir}/t.bul" "${bul_text}")
    file(WRITE "${dir}/t.inp" "${inp_text}")
    file(REMOVE "${dir}/t.res")
    execute_process(COMMAND "${PROGRAM}" -b t.bul -i t.inp -o t.res WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
    file(STRINGS "${dir}/t.res" result REGEX "^ *[0-9]")
    if(NOT code EQUAL 1 OR NOT err MATCHES "\\*\\*\\* error[^\n]*${message}" OR NOT result STREQUAL "")
        message(FATAL_ERROR "expected \"${message}\" (${code}): ${err}\nfor\n${bul_text}\n${inp_text}")
    endif()
endfunction()

# a keyword at the end of the file, without a line end: "ei: 70" was in the memory behind it
expect_stop("a number is missing or not complete[^\n]*: EI:" "${bul}EI:" "${inp}")
expect_stop("a number is missing or not complete[^\n]*: pb:" "${bul}pb:" "${inp}")

# the programs used lines without a colon, or with another character instead of it
foreach(line "EI" "EI\n" "po" "ef 78" "ef\t78" "vr= -8" "vr\;-3" "ep 1.e-3" "ei : 70" "sr 1 0 0" "po O_atm 0 0 1.6"
             "po :O_atm 0 0 1.6" "pb\; Ni_BVH 0 0 0")
    string(REGEX REPLACE "^(..).*" "\\1" key "${line}")
    expect_stop("the colon behind the keyword .${key}. is missing: ${key}" "${bul}\t${line}" "${inp}")
    expect_stop("the colon behind the keyword .${key}. is missing: ${key}" "${bul}" "${inp}${line}\n")
endforeach()

# lines with more than 255 characters: comments are cut, others are an error
string(REPEAT "ei: 71 " 60 long)
run("${bul}# ${long}\nc: ${long}\nlm: 5 # ${long}\n" "${inp}")
if(NOT curves STREQUAL expected OR err MATCHES "check_input_files")
    message(FATAL_ERROR "long comments: ${curves}\n${err}")
endif()
string(REPEAT " " 250 blanks)
expect_stop("a line has more than 255 characters: lm:" "${bul}lm:${blanks}5  6\n" "${inp}")
expect_stop("a line has more than 255 characters: lm:" "${bul}" "${inp}lm:${blanks}${blanks}${blanks}${blanks}${blanks}5\n")
expect_stop("a line has more than 255 characters: po:" "${bul}" "${inp}po:${blanks}  O_atm 0 0 1.6\n")

# lines which fill the buffer of 256 characters, with their line end or without it: the next line must not be lost
string(REPLACE "lm: 5\n" "" without "${bul}")
foreach(length 253 254 255 256 257)
    foreach(end "\n" "\r\n")
        math(EXPR n "${length} - 5")
        string(REPEAT " " ${n} blanks)
        math(EXPR n "${length} - 2")
        string(REPEAT "x" ${n} comment)
        set(cases "# ${comment}" "C ${comment}" " c${comment}")
        if(length LESS 256)
            list(APPEND cases "lm:${blanks} 5" "ve:${blanks} 9")
        endif()
        foreach(line IN LISTS cases)
            if(line MATCHES "^lm")
                run("${without}${line}${end}" "${inp}")
            else()
                run("${without}${line}${end}lm: 5${end}ve: 0.3${end}" "${inp}")
            endif()
            check_warnings("t.bul" "unknown")
            if(NOT curves STREQUAL expected)
                message(FATAL_ERROR "${length} characters: ${line}\n${curves}\ninstead of\n${expected}")
            endif()
        endforeach()
    endforeach()
endforeach()
# only blanks behind the last character of the buffer, also a line of blanks
string(REPEAT " " 700 blanks)
foreach(end "" "\n" "\r\n")
    run("${blanks}${blanks}\n${without}lm: 5${blanks}\t${end}" "${inp}po: Ni_BVH 0 1.4370 4.0646 dr1 0.05${blanks}${end}")
    set(long "${curves}")
    run("${bul}" "${inp}po: Ni_BVH 0 1.4370 4.0646 dr1 0.05")
    if(NOT curves STREQUAL long OR curves STREQUAL expected OR err MATCHES "check_input_files")
        message(FATAL_ERROR "blanks at the end: ${long}\ninstead of\n${curves}\n${err}")
    endif()
endforeach()
# blanks in front of the keyword, and a comment behind many blanks
string(REPEAT " " 249 blanks_249)
foreach(line "${blanks}\tlm: 5" "lm: 5${blanks_249}# 6 7" "lm: 5${blanks_249} # 6 7" "lm: 5${blanks}# 6 7" "${blanks}lm: 5${blanks}# 6")
    run("${without}${line}\n" "${inp}")
    if(NOT curves STREQUAL expected OR err MATCHES "check_input_files")
        message(FATAL_ERROR "many blanks: ${line}\n${curves}\ninstead of\n${expected}\n${err}")
    endif()
endforeach()
expect_stop("a line has more than 255 characters: lm:" "${without}lm: 5${blanks}6 # 7\n" "${inp}")
expect_stop("a line has more than 255 characters: lm:" "${without}lm: 5${blanks_249} 6 # 7\n" "${inp}")
# "spp:" is only for csearch, which reads longer lines
string(REPEAT " 1.25" 90 numbers)
run("${bul}" "${inp}spn: 90\n SPP: 0 z${numbers}\n${blanks}spp: 0 z${numbers}\n")
if(NOT curves STREQUAL expected OR err MATCHES "check_input_files")
    message(FATAL_ERROR "spp: ${curves}\n${err}")
endif()

# one file with two names has everything
file(WRITE "${dir}/one.inp" "${bul}${inp}lx: 5\n")
execute_process(COMMAND "${PROGRAM}" -b one.inp -i ./one.inp -o t.res WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
check_warnings("one.inp" "unknown" "lx: 5")
if(NOT code EQUAL 0 OR NOT curves STREQUAL expected)
    message(FATAL_ERROR "one file with two names: ${code}\n${curves}\n${err}")
endif()

# a named pipe: it can only be read once, too
find_program(SH sh)
find_program(MKFIFO mkfifo)
if(PIPES AND SH AND MKFIFO)
    file(WRITE "${dir}/t.bul" "${bul}")
    file(WRITE "${dir}/t.inp" "${inp}xx: 3\n")
    file(REMOVE "${dir}/t.res")
    execute_process(COMMAND "${MKFIFO}" pipe.inp WORKING_DIRECTORY "${dir}" COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${SH}" -c "cat t.inp > pipe.inp & exec \"$0\" -b t.bul -i pipe.inp -o t.res" "${PROGRAM}"
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 60)
    file(REMOVE "${dir}/pipe.inp")
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "named pipe: ${code} ${err}")
    endif()
    file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
    check_warnings("pipe.inp" "unknown" "xx: 3")
    if(NOT curves STREQUAL expected)
        message(FATAL_ERROR "named pipe:\n${curves}\ninstead of\n${expected}")
    endif()
endif()

# no overlayer atoms
expect_stop("no overlayer atoms" "${bul}" "")

# The overlayer file can be a pipe or the standard input, which can only be read once.
if(PIPES AND EXISTS "/dev/stdin")
    file(WRITE "${dir}/t.bul" "${bul}")
    file(WRITE "${dir}/t.inp" "${inp}xx: 3\n")
    foreach(input file pipe)
        if(input STREQUAL "file")
            set(command COMMAND "${PROGRAM}" -b t.bul -i /dev/stdin -o t.res INPUT_FILE t.inp)
        else()
            set(command COMMAND "${CMAKE_COMMAND}" -E cat t.inp COMMAND "${PROGRAM}" -b t.bul -i /dev/stdin -o t.res)
        endif()
        file(REMOVE "${dir}/t.res")
        execute_process(${command} WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "standard input (${input}): ${code} ${err}")
        endif()
        file(STRINGS "${dir}/t.res" curves REGEX "^ *[0-9]")
        check_warnings("/dev/stdin" "unknown" "xx: 3")
        if(NOT curves STREQUAL expected)
            message(FATAL_ERROR "standard input (${input}):\n${curves}\ninstead of\n${expected}")
        endif()
    endforeach()
endif()

# the example files have only known keywords
file(GLOB files "${MODELS}/*/*.bul" "${MODELS}/*/*.inp" "${MODELS}/*.bul" "${MODELS}/*.inp")
if(NOT files)
    message(FATAL_ERROR "no example files in ${MODELS}")
endif()
foreach(file ${files})
    file(STRINGS "${file}" lines REGEX "^[ \t]*[A-Za-z0-9]+:")
    foreach(line IN LISTS lines)
        if(line MATCHES "^[ \t]*([abdefgh-zABDEFGH-Z0-9][a-zA-Z0-9]?[a-zA-Z0-9]?):")
            string(TOLOWER "${CMAKE_MATCH_1}" key)
            list(APPEND keys "${key}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES keys)
string(REPLACE ";" ": 1\n" keys "${keys}: 1\n")
string(REGEX REPLACE "(^|\n)([abpmve][a-z0-9]|lm): 1" "" keys "${keys}")   # used above
run("${bul}" "${inp}${keys}")
if(err MATCHES "check_input_files")
    message(FATAL_ERROR "keywords of the example files: ${err}")
endif()
