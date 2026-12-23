# Every curve in the control file must be used, whether or not the file ends
# with a blank line.
# Variables: PROGRAM
set(dir "${CMAKE_CURRENT_BINARY_DIR}/crfac_example")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

set(res "#bn 2\n#bi 0 0.0 0.0 0\n#bi 1 1.0 0.0 0\n#en 40 50 206 4\n")
set(same "")
set(other "")
foreach(i RANGE 0 39)
    math(EXPR e "50 + 4 * ${i}")
    math(EXPR a "100 + (${i} * ${i} * 7) % 90")
    math(EXPR b "100 + (${i} * 37) % 80")
    math(EXPR c "100 + (${i} * ${i} * 11) % 70")
    string(APPEND res "${e}.0 ${a}e-5 ${b}e-5\n")
    string(APPEND same "${e} ${a}e-5\n")
    string(APPEND other "${e} ${c}e-5\n")
endforeach()
file(WRITE "${dir}/t.res" "${res}")
file(WRITE "${dir}/same.dat" "${same}")
file(WRITE "${dir}/other.dat" "${other}")
set(curve_1 "ef=same.dat:ti=(0.00,0.00):id=1:wt=1.\n")
set(curve_2 "ef=other.dat:ti=(1.00,0.00):id=2:wt=1.\n")

# r_factor(<output variable> <control file content>)
function(r_factor var content)
    file(WRITE "${dir}/c.ctr" "${content}")
    execute_process(COMMAND "${PROGRAM}" -c c.ctr -t t.res -r r2 -s 0,0,1
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0 OR NOT out MATCHES "(^|\n)([0-9.]+) [0-9.]+ [-0-9.]+ ([0-9.]+)")
        message(FATAL_ERROR "crfac failed (${code}): ${out} ${err}")
    endif()
    set(${var} "${CMAKE_MATCH_2} range ${CMAKE_MATCH_3}" PARENT_SCOPE)
    set(${var}_r "${CMAKE_MATCH_2}" PARENT_SCOPE)
endfunction()

r_factor(one "${curve_1}")
r_factor(two "${curve_1}${curve_2}")
r_factor(two_blank "# comment\n${curve_1}\n${curve_2}\n")
string(REGEX REPLACE "\n$" "" curve_2_open "${curve_2}")
r_factor(two_open "${curve_1}${curve_2_open}")
if(NOT two STREQUAL two_blank OR NOT two STREQUAL two_open)
    message(FATAL_ERROR "R factor depends on blank lines: ${two} / ${two_blank} / ${two_open}")
endif()
if(one STREQUAL two OR one_r STREQUAL two_r)
    message(FATAL_ERROR "The last curve was ignored: ${one} / ${two}")
endif()
message(STATUS "one curve: ${one}, two curves: ${two}")

# expect_error(<message> <control file content> <result file content>)
function(expect_error message content result)
    file(WRITE "${dir}/e.ctr" "${content}")
    file(WRITE "${dir}/e.res" "${result}")
    execute_process(COMMAND "${PROGRAM}" -c e.ctr -t e.res -r r2 -s 0,0,1
        WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 1 OR NOT err MATCHES "${message}")
        message(FATAL_ERROR "expected \"${message}\" (${code}): ${out} ${err}")
    endif()
endfunction()

# the last row has one of two intensities
string(REGEX REPLACE " [^ \n]+\n$" "" short "${res}")
expect_error("only 1 of 2 intensities" "${curve_1}" "${short}")
# 255 characters fit into the line buffer, 256 do not
string(REGEX REPLACE "\n$" "" curve_1_open "${curve_1}")
string(LENGTH "${curve_1_open}" length)
math(EXPR fill "255 - ${length} - 1")
string(REPEAT "x" ${fill} fill)
r_factor(long "${curve_1_open}:${fill}\n")
if(NOT long STREQUAL one)
    message(FATAL_ERROR "line with 255 characters: ${long} instead of ${one}")
endif()
expect_error("line is too long" "${curve_1_open}:${fill}x\n" "${res}")
expect_error("line is too long" "${curve_1_open}:${fill}x" "${res}")

# r_same(<name> <result file content> <control file content>): as for curve 1
function(r_same name result content)
    if(NOT result STREQUAL "")
        file(WRITE "${dir}/t.res" "${result}")
    endif()
    r_factor(value "${content}")
    if(NOT value STREQUAL one)
        message(FATAL_ERROR "${name}: ${value} instead of ${one}")
    endif()
endfunction()

# rows with more than 15 characters per number; the exponent comes last
string(REPEAT "0" 200 zeros)
string(REGEX REPLACE " 1([0-9][0-9])e-5" " 1.\\1${zeros}e-3" wide "${res}")
r_same("long rows" "${wide}" "${curve_1}")

# a beam without intensity is ignored, but not if there is no other one
string(REGEX REPLACE "#bn 2\n" "#bn 3\n" dark "${res}")
string(REGEX REPLACE "(#en )" "#bi 2 2.0 0.0 0\n\\1" dark "${dark}")
string(REGEX REPLACE "(e-5)\n" "\\1 0.0\n" dark "${dark}")
set(curve_dark "ef=same.dat:ti=(2.00,0.00):id=3:wt=0.\n")
r_same("dark beam" "${dark}" "${curve_1}${curve_dark}")
expect_error("no IV curve" "${curve_dark}" "${dark}")

# a beam which is not in the file is an error; one of several beams may be missing
foreach(beam "(9.00,0.00)" "typo")
    expect_error("is in the theoretical input" "${curve_1}ef=other.dat:ti=${beam}:id=2:wt=1.\n" "${res}")
endforeach()
r_same("one of two beams" "${res}" "ef=same.dat:ti=(0.00,0.00)+(9.00,0.00):id=1:wt=1.\n")

# line ends of Windows
file(WRITE "${dir}/unix.res" "${res}")
configure_file("${dir}/unix.res" "${dir}/t.res" NEWLINE_STYLE DOS)
r_same("CR LF" "" "${curve_1}")
