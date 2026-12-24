# Install into a new folder, move the folder, and run an example with the installed
# programs and the installed files only.
#
# Variables: BUILD (build directory), CONFIG
cmake_minimum_required(VERSION 3.16)

set(first "${CMAKE_CURRENT_BINARY_DIR}/install/first")
set(prefix "${CMAKE_CURRENT_BINARY_DIR}/install/cleed")
file(REMOVE_RECURSE "${CMAKE_CURRENT_BINARY_DIR}/install")
unset(ENV{DESTDIR})
# "uninstall" needs the list of the real installation, therefore give it back afterwards
set(manifest "${BUILD}/install_manifest.txt")
set(saved "${CMAKE_CURRENT_BINARY_DIR}/install_manifest.saved")
if(EXISTS "${manifest}")
    file(RENAME "${manifest}" "${saved}")
endif()
execute_process(
    COMMAND ${CMAKE_COMMAND} --install "${BUILD}" --prefix "${first}" --config "${CONFIG}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
file(REMOVE "${manifest}")
if(EXISTS "${saved}")
    file(RENAME "${saved}" "${manifest}")
endif()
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
run("^0[.][0-9]+" debye -D 343 -M 63.546)
foreach(program csearch latt ftsmooth)
    run("." ${program} -h)
endforeach()
if(NOT WIN32)                        # the DLL of libtiff is not installed
    if (MKIV)
        run("." mkiv -h)
    endif()
endif()
# these programs start with an error message without arguments, but they must start
foreach(program caoi_leed caoi_rfac)
    execute_process(COMMAND "${prefix}/bin/${program}" WORKING_DIRECTORY "${work}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code MATCHES "^[01]$" OR "${out}${err}" STREQUAL "")
        message(FATAL_ERROR "${program}: '${code}' ${out}${err}")
    endif()
endforeach()

# compile the example of the library with the installed files
foreach(file include/cleed_core.h include/cleed_core.hpp)
    if(NOT EXISTS "${prefix}/${file}")
        message(FATAL_ERROR "${file} is missing")
    endif()
endforeach()
file(GLOB libraries RELATIVE "${prefix}/lib" "${prefix}/lib/*cleed_core*")
if(libraries STREQUAL "")
    message(FATAL_ERROR "the library cleed_core is missing")
endif()
if(CC)
    separate_arguments(flags UNIX_COMMAND "${CFLAGS}")
    if(SYSROOT)
        list(APPEND flags -isysroot "${SYSROOT}")
    endif()
    execute_process(
        COMMAND "${CC}" ${flags} "${prefix}/examples/library/compare.c" "-I${prefix}/include" "-L${prefix}/lib" -lcleed_core
            -lm "-Wl,-rpath,${prefix}/lib" -o "${prefix}/bin/compare"
        WORKING_DIRECTORY "${work}" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "the example of the library does not compile: ${out}${err}")
    endif()
    run("^Rp = 0[.]" compare nicu_11.smo2 nicu_11.fsm)
endif()
