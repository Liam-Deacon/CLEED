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

# results(<variable>): leaves only the lines with R factors. A build with debug output prints much more.
function(results var)
    string(REGEX MATCHALL "\n[0-9.]+ ([0-9.]+|inf) [-0-9.]+ [0-9.]+\t[^\n]*" lines "\n${${var}}")
    list(JOIN lines "" lines)
    string(REGEX REPLACE "^\n" "" lines "${lines}\n")
    set(${var} "${lines}" PARENT_SCOPE)
endfunction()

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
# curve 1 is the theoretical curve itself: both must be smoothed in the same way
if(one_r GREATER 0.0001)
    message(FATAL_ERROR "R factor of identical curves: ${one_r}")
endif()

# lists of beams: blanks, weights in front of a beam and behind it
set(sum "ef=other.dat:ti=(0.00,0.00)*0.2+(1.00,0.00)*0.8:id=1:wt=0.5\n")
r_factor(sum "${sum}")
r_factor(only_first "ef=other.dat:ti=(0,0):id=1:wt=0.5\n")
r_factor(only_second "ef=other.dat:ti=(1,0):id=1:wt=0.5\n")
if(sum STREQUAL only_first OR sum STREQUAL only_second)
    message(FATAL_ERROR "The curves are not added: ${sum}")
endif()
foreach(list "(0,0)*0.2 + (1,0)*0.8" "0.2*(0,0)+0.8*(1,0)" " ( 0 , 0 ) * 0.2+( 1.0 , 0 )*.8 " "\t(0,\t0)*0.2\t+\t(1,0)*0.8" "(1,0)*0.8+(0,0)*0.2"
        "+(0,0)*2e-1+(1,0)*8e-1" "(0,0)*0.1+(1,0)*0.8+(0,0)*0.1" "0.4*(0,0)*0.5+(1,0)*0.8" "-(0,0)*-0.2+(1,0)*0.8" "(0,0)*0.2-(1,0)*-0.8"
        "(0,0)*0.2+(1,0)*0.8+(7,7)")
    foreach(end ":id=1:wt=0.5" " id=1 wt=0.5" " # comment wt=0.5" "\t:id=1" "# ti=(1,0)" " # ti=(1,0)")
        r_factor(value "ef=other.dat:ti=${list}${end}\n")
        if(NOT value STREQUAL sum)
            message(FATAL_ERROR "ti=${list}${end}: ${value} instead of ${sum}")
        endif()
    endforeach()
endforeach()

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

foreach(list "" "(0,0" "(0|0)" "0,0" "(0,0)(1,0)" "(0,0)*" "(0,0)+" "(0,0)*x" "2(0,0)" "(0,0) 0.5" "(a,b)" "(nan,0)"
        "(0,0)*0.2+*(1,0)" "(0,0),(1,0)" "(0 0)" "--(0,0)" "(0,0) typo +(1,0)" "(0,0)*1.d-1+(1,0)" "1e308*(0,0)*2+(1,0)"
        "(0,0)*0.2wt=1" "(0,0) & (1,0)" "(0,0) and (1,0)" "(0,0)*0,2+(1,0)*0,8")
    expect_error("is not a list of beams" "${curve_1}ef=other.dat:ti=${list}:id=2:wt=1.\n" "${res}")
endforeach()
# numbers which are not complete: 0.5d-1 is not 0.5
foreach(number 0.5d-1 0,5 1/2 x "" 0x1 nan)
    expect_error("a number is expected behind .wt=." "${curve_1}ef=other.dat:ti=(1,0):wt=${number}\n" "${res}")
    expect_error("a number is expected behind .e0=." "${curve_1}ef=other.dat:e0=${number}:ti=(1,0)\n" "${res}")
endforeach()
string(REGEX REPLACE "(70.0 [0-9]+)e-5" "\\1d-5" fortran "${res}")
expect_error("only 0 of 2 intensities found for energy 70.00" "${curve_1}" "${fortran}")
string(REPLACE "\n54.0 " "\n5.4d1 " fortran "${res}")
expect_error("cannot read the energy on line 6 of the theoretical input" "${curve_1}" "${fortran}")
string(REPLACE "\n54.0 " "\n# comment\n\nwrong " unreadable "${res}")
expect_error("cannot read the energy on line 8 of the theoretical input" "${curve_1}" "${unreadable}")
string(REGEX REPLACE "(\n70 [0-9]+)e-5" "\\1d-5" fortran "${same}")
file(WRITE "${dir}/fortran.dat" "${fortran}")
expect_error("a number is not complete in file .fortran.dat.: 70 " "ef=fortran.dat:ti=(0,0)\n" "${res}")
# a comment does not change the weight of a curve
r_factor(value "${curve_1}ef=other.dat:ti=(1.00,0.00):id=2:wt=1. # wt=0\n")
if(NOT value STREQUAL two)
    message(FATAL_ERROR "wt in a comment: ${value} instead of ${two}")
endif()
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
expect_error("is in the theoretical input" "${curve_1}ef=other.dat:ti=(9.00,0.00):id=2:wt=1.\n" "${res}")
expect_error("is not a list of beams" "${curve_1}ef=other.dat:ti=typo:id=2:wt=1.\n" "${res}")
r_same("one of two beams" "${res}" "ef=same.dat:ti=(0.00,0.00)+(9.00,0.00):id=1:wt=1.\n")

# two beams of a large superstructure: the nearest one is used, not the first one
string(REGEX REPLACE "#bn 2\n.*(#en )" "#bn 3\n#bi 0 0.0098 0.0 0\n#bi 1 0.0 0.0 0\n#bi 2 1.0 0.0 0\n\\1" near "${res}")
string(REGEX REPLACE "\n([0-9.]+) ([^ \n]+) ([^ \n]+)" "\n\\1 \\3 \\2 \\3" near "${near}")
r_same("nearest beam" "${near}" "${curve_1}")

# line ends of Windows
file(WRITE "${dir}/unix.res" "${res}")
configure_file("${dir}/unix.res" "${dir}/t.res" NEWLINE_STYLE DOS)
r_same("CR LF" "" "${curve_1}")

# The measured curve is the theoretical one, moved by a known shift and with
# other intensities outside the theoretical range (70 to 118 eV). The overlap
# must move with the shift: the best R factor is 0, and the range is 48 eV.
# All energies are multiples of the step, no intensity is interpolated.
foreach(shift -8 -4 4 8)
    set(theory "#bn 1\n#bi 0 0.0 0.0 0\n#en 13 70 118 4\n")
    set(measured "")
    foreach(i RANGE -5 17)
        math(EXPR e "70 + 4 * ${i}")
        math(EXPR shifted "${e} + ${shift}")
        math(EXPR a "100 + (${i} * ${i} * 7) % 90")
        if(i GREATER -1 AND i LESS 13)
            string(APPEND theory "${e}.0 ${a}e-5\n")
        else()
            math(EXPR a "20 + 300 * (${i} * ${i} % 2)")
        endif()
        string(APPEND measured "${shifted} ${a}e-5\n")
    endforeach()
    file(WRITE "${dir}/shift.res" "${theory}")
    file(WRITE "${dir}/shift.dat" "${measured}")
    file(WRITE "${dir}/shift.ctr" "ef=shift.dat:ti=(0.00,0.00):id=1:wt=1.\n")
    # -v 0.1: no smoothing, it depends on the intensities outside the range
    execute_process(COMMAND "${PROGRAM}" -c shift.ctr -t shift.res -r r2 -v 0.1 -s -12,12,4
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0 OR NOT out MATCHES "(^|\n)([0-9.]+) [0-9.]+ ([-0-9.]+) ([0-9.]+)")
        message(FATAL_ERROR "crfac failed (${code}): ${out} ${err}")
    endif()
    if(CMAKE_MATCH_2 GREATER 0.0001 OR NOT CMAKE_MATCH_3 EQUAL shift OR NOT CMAKE_MATCH_4 EQUAL 48)
        message(FATAL_ERROR "shift ${shift}: R = ${CMAKE_MATCH_2} at ${CMAKE_MATCH_3}, range ${CMAKE_MATCH_4}")
    endif()
endforeach()

# expect_r(<name> <options> <theory> <measured> <R factor> <shift> <range>)
# for lists of energies and intensities. The expected values come from a
# separate program (smoothing, natural spline, R factor).
function(expect_r name options theory measured r shift range)
    list(LENGTH theory n)
    math(EXPR n "${n} / 2")
    set(rows "")
    set(ctr "")
    foreach(kind theory measured)
        set(text "")
        set(values "${${kind}}")
        while(values)
            list(POP_FRONT values e i)
            string(APPEND text "${e} ${i}\n")
        endwhile()
        set(${kind}_text "${text}")
    endforeach()
    file(WRITE "${dir}/r.res" "#bn 1\n#bi 0 0.0 0.0 0\n#en ${n} 0 0 0\n${theory_text}")
    file(WRITE "${dir}/r.dat" "${measured_text}")
    file(WRITE "${dir}/r.ctr" "ef=r.dat:ti=(0.00,0.00):id=1:wt=1.\n")
    execute_process(COMMAND "${PROGRAM}" -c r.ctr -t r.res -r rp ${options}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0 OR NOT out MATCHES "(^|\n)([0-9.]+) [0-9.]+ ([-0-9.]+) ([0-9.]+)")
        message(FATAL_ERROR "${name}: crfac failed (${code}): ${out} ${err}")
    endif()
    set(result "${CMAKE_MATCH_2} at ${CMAKE_MATCH_3}, range ${CMAKE_MATCH_4}")
    set(err "${err}" PARENT_SCOPE)
    if(NOT result STREQUAL "${r} at ${shift}, range ${range}")
        message(FATAL_ERROR "${name}: ${result} instead of ${r} at ${shift}, range ${range}")
    endif()
endfunction()

expect_r("different curves" "-v;4;-s;0,0,1" "50;1;51;4;52;2;53;6;54;1"
    "50;2;51;1;52;3;53;5;54;2" 0.182089 0.00 4.00)
expect_r("uneven steps" "-v;4;-s;0,0,1" "50;1;51;3;52;9;60;4;61;1"
    "50;2;53;3;55;7;58;5;62;2" 0.391814 0.00 11.00)
# the overlap starts between two measured points
set(curve "50;1;54;4;58;2")
expect_r("overlap from 51 eV" "-v;4;-s;1,1,1" "${curve}" "${curve}" 0.101613 1.00 7.00)
expect_r("overlap to 57 eV" "-v;4;-s;-1,-1,1" "${curve}" "${curve}" 0.101613 -1.00 7.00)
expect_r("overlap from 55 eV" "-v;4;-s;5,5,1" "${curve}" "${curve}" 1.945395 5.00 3.00)
# no intensity between two peaks
set(curve "50;1;54;4;58;3;62;0;66;0;70;1")
expect_r("no intensity" "-v;0.25;-s;0,0,4" "${curve}" "${curve}" 0.000000 0.00 20.00)
# neither 0.7 nor the energies are exact numbers
expect_r("shift of 0.7 eV" "-v;4;-s;0,0.7,0.1" "150;1;151;5;152;3;153;6;154;2"
    "150.7;1;151.7;5;152.7;3;153.7;6;154.7;2" 0.000000 0.70 4.00)
# the spline has a mean intensity of 0 between 56 and 58 eV
expect_r("mean intensity 0" "-v;0.25;-s;0,0,2" "50;37;54;3;58;1" "50;1;54;2;58;3" 1.214901 0.00 8.00)
# The range is not a multiple of the step: the steps are smaller, but equal,
# because Rb gives each point the same weight, and the derivatives of Rs need equal steps.
expect_r("end of the range" "-v;0.2;-s;0,0,4" "50;1;54;2;57.5;10" "50;1;54;2;57.5;1" 1.381102 0.00 7.50)
expect_r("end of the range, R1" "-r;r1;-v;0.25;-s;0,0,8" "50;17;58;1;62;5" "50;1;58;2;62;3" 0.996350 0.00 12.00)
expect_r("end of the range, R2" "-r;r2;-v;0.25;-s;0,0,8" "50;17;58;1;62;5" "50;1;58;2;62;3" 1.158442 0.00 12.00)
# the spline of this curve is negative between two points
set(curve "50;1;54;1;64;1;80;1;82;100")
expect_r("identical curves, R1" "-r;r1;-v;4;-s;-2,2,0.5" "${curve}" "${curve}" 0.000000 0.00 32.00)
# both curves are constant in the overlap for a shift of 16 eV: only this shift
# cannot be used
set(curve "50;1;54;1;58;1;62;5;66;1;70;1;74;1")
expect_r("one shift without structure" "-v;0.25;-s;0,16,4" "${curve}" "${curve}" 0.000000 0.00 24.00)
execute_process(COMMAND "${PROGRAM}" -c r.ctr -t r.res -r rp -v 0.25 -s 16,16,4
    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(code EQUAL 0 OR NOT err MATCHES "no curves to compare")
    message(FATAL_ERROR "no shift with structure: crfac does not fail (${code}): ${err}")
endif()
# the intensity is exactly 0 at 62 eV in both curves
expect_r("0 in the last steps" "-v;0.25;-s;0.2,4.2,4" "50.1;10;54.1;6;58.1;2;62.1;0;66.1;0;70.1;1"
    "50.3;10;54.3;6;58.3;2;62.3;0;66.3;0;70.3;1" 0.000000 0.20 20.00)

# Only energies with an intensity in both curves are compared. Zeros at both ends of a measured curve are no intensity.
set(curve "50;2;51;1;52;3;53;5;54;2")
set(zeros "45;0;46;0;47;0;48;0;49;0;${curve};55;0;56;0")
set(theory "46;5;47;1;48;5;49;2;50;1;51;4;52;2;53;6;54;1;55;3;56;1")
expect_r("without zeros" "-v;4;-s;0,0,1" "${theory}" "${curve}" 0.427591 0.00 4.00)
expect_r("zeros at both ends" "-v;4;-s;0,0,1" "${theory}" "${zeros}" 0.427591 0.00 4.00)
expect_r("zeros in another sequence" "-v;4;-s;0,0,1" "${theory}" "${curve};56;0;49;0;55;0;45;0" 0.427591 0.00 4.00)
# Two or more zeros in a row at an end mean "not measured", a single one is a measured value
expect_r("a single zero" "-v;0.1;-s;0,0,1" "50;5;51;1;52;3;53;2" "50;0;51;1;52;3;53;2" 1.358598 0.00 3.00)
if(err MATCHES "left out")
    message(FATAL_ERROR "a single zero: ${err}")
endif()
expect_r("a single zero at each end" "-v;4;-s;0,0,1" "${theory}" "49;0;${curve};55;0" 0.414514 0.00 6.00)
expect_r("two zeros at each end" "-v;4;-s;0,0,1" "${theory}" "48;0;49;0;${curve};55;0;56;0" 0.427591 0.00 4.00)
if(NOT err MATCHES "warning [^\n]*\"r.dat\"[^\n]* 48.0 to 49.0 eV and 55.0 to 56.0 eV" OR err MATCHES "left out.*left out")
    message(FATAL_ERROR "two zeros at each end: ${err}")
endif()
# a gap of 6 eV. The usual step is 1 eV, and a peak has a width of 4 eV.
set(theory "50;1;51;3;52;9;53;4;54;1;55;2;56;6;57;9;58;5;59;2;60;1;61;4;62;8;63;3")
set(gap "50;2;51;3;52;7;53;5;54;2;60;2;61;5;62;7;63;2")
expect_r("gap in the measured curve" "-v;2;-s;0,0,0.5" "${theory}" "${gap}" 0.050013 0.00 7.00)
expect_r("gap and a shift" "-v;2;-s;1,1,0.5" "${theory}" "${gap}" 0.857411 1.00 6.00)
expect_r("gap in the calculated curve" "-v;2;-s;0,0,0.5" "${gap}" "${theory}" 0.050013 0.00 7.00)
expect_r("two gaps" "-v;2;-s;1,1,0.5" "${gap}" "${gap}" 0.694070 1.00 5.00)
expect_r("gap, R1" "-r;r1;-v;2;-s;0,0,0.5" "${theory}" "${gap}" 0.069442 0.00 7.00)
expect_r("gap, R2" "-r;r2;-v;2;-s;0,0,0.5" "${theory}" "${gap}" 0.006096 0.00 7.00)
# R1 and R2 have integrals: a piece with three points and a step of 1 eV counts twice as much as one with two points
set(steps "50;1;51;1;60;4;61;4;62;4")
set(flat "50;2;51;2;60;2;61;2;62;2")
expect_r("integral, R1" "-r;r1;-v;0.1;-s;0,0,1" "${flat}" "${steps}" 0.444444 0.00 3.00)
expect_r("integral, R2" "-r;r2;-v;0.1;-s;0,0,1" "${flat}" "${steps}" 0.181818 0.00 3.00)
# with a potential of 3 eV the gap is not wider than a peak
expect_r("no gap" "-v;3;-s;0,0,0.5" "${theory}" "${gap}" 0.785923 0.00 13.00)
# the files for diagrams have an empty line in the gap
expect_r("gap, -w" "-w;gap;-v;2;-s;0,0,1" "${theory}" "${gap}" 0.047258 0.00 7.00)
foreach(kind e t)
    file(READ "${dir}/gap.01${kind}" text)
    if(NOT text MATCHES "\n54.0+ [^\n]*\n\n60.0+ " OR NOT text MATCHES "[(]7.0 eV[)]")
        message(FATAL_ERROR "-w with a gap: ${text}")
    endif()
endforeach()
# a beam without any structure in both curves does not count
file(WRITE "${dir}/two.res" "#bn 2\n#bi 0 0.0 0.0 0\n#bi 1 1.0 0.0 0\n#en 5 0 0 0
50 1 3\n51 4 3\n52 2 3\n53 6 3\n54 1 3\n")
file(WRITE "${dir}/one.dat" "50 2\n51 1\n52 3\n53 5\n54 2\n")
file(WRITE "${dir}/constant.dat" "50 3\n51 3\n52 3\n53 3\n54 3\n")
set(one "ef=one.dat:ti=(0.00,0.00):id=1:wt=1.\n")
set(constant "ef=constant.dat:ti=(1.00,0.00):id=2:wt=1.\n")
foreach(type rp rs)
    foreach(curves "${one}" "${one}${constant}")
        file(WRITE "${dir}/two.ctr" "${curves}")
        execute_process(COMMAND "${PROGRAM}" -c two.ctr -t two.res -r ${type} -v 4 -s 0,0,1
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
        if(NOT code EQUAL 0 OR NOT out MATCHES "(^|\n)([0-9.]+) [0-9.]+ [-0-9.]+ 4.00")
            message(FATAL_ERROR "constant beam, ${type}: exit code ${code} ${out} ${err}")
        endif()
        if(curves STREQUAL one)
            set(expected "${CMAKE_MATCH_2}")
        elseif(NOT CMAKE_MATCH_2 STREQUAL expected)
            message(FATAL_ERROR "constant beam, ${type}: ${CMAKE_MATCH_2} instead of ${expected}")
        endif()
    endforeach()
endforeach()
if(NOT expected MATCHES "^0[.][0-9]*[1-9]")
    message(FATAL_ERROR "constant beam: ${expected}")
endif()
# a measured curve with only zeros was not measured
file(WRITE "${dir}/dark.dat" "50 0\n51 0\n52 0\n53 0\n54 0\n")
file(WRITE "${dir}/two.ctr" "ef=dark.dat:ti=(1.00,0.00):id=2:wt=1.\n${one}")
execute_process(COMMAND "${PROGRAM}" -c two.ctr -t two.res -r rs -v 4 -s 0,0,1
    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
results(out)
if(NOT code EQUAL 0 OR NOT out MATCHES "^${expected} [0-9.]+ 0.00 4.00" OR
   NOT err MATCHES "IV curve No. 0 is not used: less than two measured intensities are left")
    message(FATAL_ERROR "measured curve with only zeros: ${code} ${out} instead of ${expected} ${err}")
endif()

# Option -l, for a search of the angle: a beam which was measured, but does not exist in the theory, adds 10. The beam (3,0)
# never emerges, (4,0) emerges at 58 eV, and (2,0) is not in the file at all.
file(WRITE "${dir}/lost.res" "#bn 4\n#bi 0 0.0 0.0 0\n#bi 1 1.0 0.0 0\n#bi 2 3.0 0.0 0\n#bi 3 4.0 0.0 0\n#en 14 50 63 1
50 1 3 0 0\n51 4 3 0 0\n52 2 3 0 0\n53 6 3 0 0\n54 1 3 0 0\n55 2 3 0 0\n56 7 3 0 0\n57 9 3 0 0\n58 4 3 0 2\n59 1 3 0 5
60 3 3 0 1\n61 5 3 0 2\n62 2 3 0 6\n63 1 3 0 2\n")
file(WRITE "${dir}/low.dat" "50 2\n51 5\n52 2\n53 6\n54 2\n55 2\n56 7\n57 9\n")
file(WRITE "${dir}/high.dat" "64 2\n65 1\n66 3\n67 5\n68 2\n")
set(first "ef=low.dat:ti=(0.00,0.00):id=1:wt=1.\n")
set(absent "ef=low.dat:ti=(2.00,0.00):id=3:wt=1.\n")
set(dark "ef=low.dat:ti=(3.00,0.00):id=3:wt=1.\n")
set(late "ef=low.dat:ti=(4.00,0.00):id=3:wt=1.\n")
function(lost expected_code expected_out expected_err curves shifts)
    file(WRITE "${dir}/lost.ctr" "${curves}")
    execute_process(COMMAND "${PROGRAM}" -c lost.ctr -t lost.res -r rs -v 4 -s ${shifts} ${ARGN}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    results(out)
    if(NOT code EQUAL expected_code OR NOT out MATCHES "(^|\n)${expected_out}" OR NOT err MATCHES "${expected_err}")
        message(FATAL_ERROR "lost beams, ${curves} ${shifts} ${ARGN}: ${code} ${out} ${err}\nexpected: ${expected_out}")
    endif()
    set(out "${out}" PARENT_SCOPE)
endfunction()
lost(0 "0[.][0-9]+ [0-9.]+ 0.00 7.00" "" "${first}" 0,0,1)
string(REGEX REPLACE "^0[.]([0-9]+) .*" "\\1" digits "${out}")
lost(1 "" "[*][*][*] error .*no beam of" "${first}${absent}" 0,0,1)
lost(0 "10[.]${digits} [0-9.]+ 0.00 7.00" "[*] warning .*no beam of" "${first}${absent}" 0,0,1 -l)
lost(0 "0[.]${digits} [0-9.]+ 0.00 7.00" "curve is ignored" "${first}${dark}" 0,0,1)
lost(0 "10[.]${digits} [0-9.]+ 0.00 7.00" "0 non-zero theoretical" "${first}${dark}" 0,0,1 --lost)
lost(0 "20[.]${digits} [0-9.]+ 0.00 7.00\t[^\n]*\n0[.]${digits} [^\n]*id=1\n$" "" "${dark}${first}${absent}" 0,0,1 -l -a all)
lost(0 "20[.]000000 inf 0.00 0.00" "" "${dark}${absent}" 0,0,1 -l)
lost(1 "" "no IV curve in" "${dark}" 0,0,1)
# not lost: a weight of 0, or energies which were not calculated
lost(0 "0[.]${digits} [0-9.]+ 0.00 7.00" "" "${first}ef=low.dat:ti=(2.00,0.00):id=3:wt=0\n" 0,0,1 -l)
foreach(beam "0" "2" "3")
    lost(0 "0[.]${digits} [0-9.]+ 0.00 7.00" "" "${first}ef=high.dat:ti=(${beam}.00,0.00):id=3:wt=1.\n" 0,0,1 -l)
endforeach()
# (4,0) begins above all measured points: it is lost, also if there are common energies with another shift
lost(0 "0[.]${digits} [0-9.]+ 0.00 7.00" "100 % of .*IV curve No. 1 [^\n]*low.dat.*No overlap|No overlap.*100 % of .*IV curve No. 1 [^\n]*low.dat"
     "${first}${late}" 0,0,1)
lost(0 "10[.]${digits} [0-9.]+ 0.00 7.00[^\n]*lost beams: 10.000000\n$" "No overlap" "${first}${late}" 0,0,1 -l)
foreach(shift -4 -2 0)
    lost(0 "1[01][.][0-9]+ [0-9.]+ ${shift}.00 [^\n]*lost beams: 10.000000\n$" "" "${first}${late}" ${shift},${shift},1 -l)
endforeach()

# A beam which is lost only in part adds a part of 10: the measured points at energies where the beam does not exist, but
# not those less than 4 eV (the option -v) below its first energy.
# partly_lost(<first energy of the beam> <step of the calculated energies> <lost points of 21>)
set(before 0)
function(partly_lost first step points)
    set(measured "")
    set(theory "")
    set(n 0)
    foreach(energy RANGE 50 80 ${step})
        math(EXPR i "2 + (${energy} * ${energy}) % 11")
        set(weak 0)
        if(NOT energy LESS first)
            set(weak ${i})
        endif()
        string(APPEND theory "${energy} ${i} ${weak}\n")
        math(EXPR n "${n} + 1")
    endforeach()
    foreach(energy RANGE 50 70)
        math(EXPR i "2 + (${energy} * ${energy}) % 11")
        string(APPEND measured "${energy} ${i}\n")
    endforeach()
    file(WRITE "${dir}/part.dat" "${measured}")
    file(WRITE "${dir}/part.res" "#bn 2\n#bi 0 0.0 0.0 0\n#bi 1 1.0 0.0 0\n#en ${n} 50 80 ${step}\n${theory}")
    file(WRITE "${dir}/part.ctr" "ef=part.dat:ti=(0.00,0.00):id=1:wt=1.\nef=part.dat:ti=(1.00,0.00):id=1:wt=1.\n")
    execute_process(COMMAND "${PROGRAM}" -c part.ctr -t part.res WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE without ERROR_VARIABLE err)
    results(without)
    math(EXPR half "2 * ${points}")
    if(NOT code EQUAL 0 OR without MATCHES "lost beams" OR (half GREATER 21 AND NOT err MATCHES "measured points of IV curve No. 1 ") OR
       (NOT half GREATER 21 AND err MATCHES "measured points of"))
        message(FATAL_ERROR "partly lost, ${first}: ${code} ${without} ${err}")
    endif()
    string(REGEX MATCH "^[0-9.]+" r "${without}")
    string(REGEX MATCH " [-0-9.]+ [0-9.]+\t" shift "${without}")
    execute_process(COMMAND "${PROGRAM}" -c part.ctr -t part.res -l WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE with)
    results(with)
    # millionths: cmake has only whole numbers
    math(EXPR penalty "(20000000 * ${points} + 21) / 42")
    string(REPLACE "." "" r "${r}")
    math(EXPR sum "1${r} - 10000000 + ${penalty}")
    string(REGEX MATCH "^([0-9]+)[.]([0-9]+)" value "${with}")
    string(REGEX MATCH "([1-9][0-9]*)?[0-9]$" value "${CMAKE_MATCH_1}${CMAKE_MATCH_2}")
    math(EXPR difference "${value} - ${sum}")
    string(FIND "${with}" "${shift}" same_shift)
    if(NOT code EQUAL 0 OR difference GREATER 1 OR difference LESS -1 OR same_shift LESS 0)
        message(FATAL_ERROR "partly lost, ${first}: ${with} instead of ${sum} (without -l: ${without})")
    endif()
    if(value LESS before)
        message(FATAL_ERROR "partly lost, ${first}: ${with} is less than ${before}, although more is lost")
    endif()
    set(before ${value} PARENT_SCOPE)
endfunction()
foreach(case 50,0 53,0 54,1 57,4 60,7 63,10 64,11 67,14 70,17 71,21 75,21)
    string(REPLACE "," ";" case "${case}")
    list(GET case 0 first)
    list(GET case 1 points)
    partly_lost(${first} 1 ${points})
endforeach()
# identical curves for the two energies which are left: without a penalty, this would be a perfect structure
file(WRITE "${dir}/part.res" "#bn 1\n#bi 0 1.0 0.0 0\n#en 5 50 54 1\n50 0\n51 0\n52 0\n53 1\n54 1\n")
file(WRITE "${dir}/part.dat" "50 1\n51 1\n52 1\n53 1\n54 1\n")
file(WRITE "${dir}/part.ctr" "ef=part.dat:ti=(1.00,0.00):id=1:wt=1.\n")
execute_process(COMMAND "${PROGRAM}" -c part.ctr -t part.res -l -r r1 -v 0.1 -s 0,0,1 WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
results(out)
if(NOT code EQUAL 0 OR NOT out MATCHES "^6.000000 [0-9.]+ 0.00 1.00\t")
    message(FATAL_ERROR "three of five points are lost: ${code} ${out} ${err}")
endif()
# with a step of 10 eV nobody knows where between 60 and 70 eV the beam begins
set(before 0)
partly_lost(70 10 11)

foreach(shifts 1,-1,-1 0,1,0 1,0,0.5)
    execute_process(COMMAND "${PROGRAM}" -c r.ctr -t r.res -s ${shifts}
        WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 1 OR NOT err MATCHES "not a range of shifts")
        message(FATAL_ERROR "-s ${shifts}: exit code ${code} ${out} ${err}")
    endif()
endforeach()
