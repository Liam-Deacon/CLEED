# Install into a new folder, move the folder, and run an example with the installed
# programs and the installed files only.
#
# Variables: BUILD (build directory), CONFIG
cmake_minimum_required(VERSION 3.16)

set(first "${CMAKE_CURRENT_BINARY_DIR}/install/first")
set(prefix "${CMAKE_CURRENT_BINARY_DIR}/install/cleed")
file(REMOVE_RECURSE "${CMAKE_CURRENT_BINARY_DIR}/install")
unset(ENV{DESTDIR})
execute_process(
    COMMAND ${CMAKE_COMMAND} --install "${BUILD}" --prefix "${first}" --config "${CONFIG}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "installation failed: ${out}${err}")
endif()
# everything must be in the folder
string(REPLACE "\n" ";" lines "${out}")
foreach(line IN LISTS lines)
    if(line MATCHES "^-- (Installing|Up-to-date): (.*)$")
        set(file "${CMAKE_MATCH_2}")
        string(FIND "${file}/" "${first}/" position)
        if(NOT position EQUAL 0 OR file MATCHES "[.][.]/")
            message(FATAL_ERROR "installed outside of the folder: ${file}")
        endif()
    endif()
endforeach()
file(GLOB_RECURSE objects "${first}/*.o" "${first}/*.obj" "${first}/CMakeCache.txt")
if(objects)
    message(FATAL_ERROR "files of the build in the installation: ${objects}")
endif()
file(RENAME "${first}" "${prefix}")

set(work "${CMAKE_CURRENT_BINARY_DIR}/install/work")
file(COPY "${prefix}/examples/models/nicu/" DESTINATION "${work}")
set(ENV{CLEED_PHASE} "${prefix}/phase")
file(READ "${work}/Ni111_Cu.bul" bulk)
file(WRITE "${work}/Ni111_Cu.bul" "${bulk}\nef: 300.\n")

function(run expected program)
    execute_process(COMMAND "${prefix}/bin/${program}" ${ARGN} WORKING_DIRECTORY "${work}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0 OR NOT "${out}${err}" MATCHES "${expected}")
        message(FATAL_ERROR "${program}: '${code}' ${out}${err}")
    endif()
endfunction()
foreach(program cleed_nsym cleed_sym cleed)
    run("." ${program} -i Ni111_Cu.inp -b Ni111_Cu.bul -o ${program}.res)
    run("[0-9.]+ +[0-9.]+ +[-0-9.]+ +[0-9.]+[ \t]+#  Rp" crfac -c Ni111_Cu.ctr -t ${program}.res)
endforeach()
foreach(program csearch latt ftsmooth)
    run("." ${program} -h)
endforeach()
