# Configure a copy of the project several times in the same folder: 1, YES and TRUE mean the
# same as ON, 0, NO and FALSE the same as OFF, and nothing of ON is left with OFF. (A copy,
# because CMake writes files like src/include/leed_ver.h into the source.)
#
# Variables: SOURCE (top folder), DIR (working folder), GENERATOR, MAKE, CC, CXX
cmake_minimum_required(VERSION 3.16)

file(REMOVE_RECURSE "${DIR}")
foreach(name CMakeLists.txt CMakeModules CPackOptions.cmake.in ChangeLog.txt LICENSE.txt Readme.md VERSION
        cmake_uninstall.cmake.in src)
    file(COPY "${SOURCE}/${name}" DESTINATION "${DIR}/source"
        PATTERN "contrib" EXCLUDE PATTERN "cleed-gui" EXCLUDE PATTERN "mkiv-gui" EXCLUDE)
endforeach()
foreach(name examples/library examples/models/nicu tests)
    file(COPY "${SOURCE}/${name}/" DESTINATION "${DIR}/source/${name}")
endforeach()
unset(ENV{CMAKE_INSTALL_PREFIX})       # a new default in CMake 3.29 and later

# Two packages which are only as complete as needed here: the GNU Scientific Library, and
# phaseshifts, which needs a compiler for Fortran
set(options BUILD_SHARED_LIBS INSTALL_DOC PACK_SOURCE USE_OPENMP WITH_GSL WITH_QT)
set(gsl "${DIR}/fake/lib")
file(WRITE "${gsl}/libgsl.a" "")
file(WRITE "${gsl}/libgslcblas.a" "")
set(arguments "-DGSL_LIBRARY=${gsl}/libgsl.a" "-DGSL_CBLAS_LIBRARY=${gsl}/libgslcblas.a")
find_program(fortran NAMES gfortran)
if(fortran)
    list(APPEND options WITH_PHASESHIFTS)
    list(APPEND arguments "-DCMAKE_Fortran_COMPILER=${fortran}" "-DCYTHON=${CMAKE_COMMAND}" "-DF2PY_EXECUTABLE=${CMAKE_COMMAND}"
        "-DPYTHON_LIBRARY=${DIR}/fake/libpython.a" "-DPYTHON_INCLUDE_DIR=${DIR}/fake")
    set(package phaseshifts-0.1.3-dev)
    file(WRITE "${DIR}/fake/${package}/phaseshifts/cython/phsh.cpp" "")
    file(WRITE "${DIR}/fake/${package}/phaseshifts/lib/libphsh.f" "      END\n")
    file(MAKE_DIRECTORY "${DIR}/build")
    execute_process(COMMAND ${CMAKE_COMMAND} -E tar cf "${DIR}/build/${package}.zip" --format=zip ${package}
        WORKING_DIRECTORY "${DIR}/fake")
else()
    message(STATUS "WITH_PHASESHIFTS is not tested, there is no gfortran")
    list(APPEND arguments -DWITH_PHASESHIFTS=OFF)
endif()

list(APPEND arguments -S "${DIR}/source" -B "${DIR}/build" -G "${GENERATOR}" "-DCMAKE_C_COMPILER=${CC}"
    "-DCMAKE_CXX_COMPILER=${CXX}" -DBUILD_MKIV=OFF -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release)
if(MAKE)
    list(APPEND arguments "-DCMAKE_MAKE_PROGRAM=${MAKE}")
endif()

# configure(<result> <more arguments> <value>...): the first value is for the first option, and
# so on, and then the first value again. The result is everything which depends on the options:
# the variables and flags, the packages, the installed files, and the commands of the linker.
function(configure result more)
    set(values "")
    set(number 0)
    list(LENGTH ARGN count)
    foreach(option IN LISTS options)
        math(EXPR index "${number} % ${count}")
        list(GET ARGN ${index} value)
        list(APPEND values "-D${option}=${value}")
        math(EXPR number "${number} + 1")
    endforeach()
    execute_process(COMMAND ${CMAKE_COMMAND} ${arguments} ${more} ${values}
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "${values}: '${code}' ${out}${err}")
    endif()
    string(REGEX REPLACE "^.*(-- BUILD_SHARED_LIBS = .*)-- Change a value with.*$" "\\1" text "${out}")
    string(REGEX REPLACE " = (1|YES|TRUE)\n" " = ON\n" text "${text}")
    string(REGEX REPLACE " = (0|NO|FALSE)\n" " = OFF\n" text "${text}")
    foreach(name CPackConfig.cmake src/cmake_install.cmake src/cleed_core/cmake_install.cmake
            src/ftsmooth/cmake_install.cmake src/leed_nsym/cmake_install.cmake src/rfac/cmake_install.cmake
            src/search/cmake_install.cmake src/scripts/cmake_install.cmake cmake_install.cmake src/search/CMakeFiles/csearch.dir/link.txt
            src/search/CMakeFiles/search.dir/link.txt src/leed_nsym/CMakeFiles/leed.dir/flags.make)
        if(EXISTS "${DIR}/build/${name}")
            file(READ "${DIR}/build/${name}" content)
            string(APPEND text "${name}:\n${content}\n")
        endif()
    endforeach()
    if(EXISTS "${DIR}/build/build.ninja")
        file(STRINGS "${DIR}/build/build.ninja" content REGEX "^  (LINK_LIBRARIES|LINK_FLAGS|FLAGS) = ")
        string(APPEND text "build.ninja:\n${content}\n")
    endif()
    set(${result} "${text}" PARENT_SCOPE)
endfunction()

function(expect_same name expected text)
    if(NOT text STREQUAL expected)
        file(WRITE "${DIR}/expected.txt" "${expected}")
        file(WRITE "${DIR}/${name}.txt" "${text}")
        message(FATAL_ERROR "${name}: not the same as with ON or OFF, see ${DIR}/${name}.txt and expected.txt")
    endif()
endfunction()

# first without Qt and with static libraries only
set(no_qt "")
foreach(version 4 5 6)
    list(APPEND no_qt -DCMAKE_DISABLE_FIND_PACKAGE_Qt${version}=ON)
endforeach()
configure(static "${no_qt}" OFF ON ON ON ON ON ON)
if(static MATCHES "WITH_QT = ON\n" OR static MATCHES "CPACK_COMPONENTS_ALL [^\n]*gui")
    message(FATAL_ERROR "the package has graphical programs without Qt")
endif()
string(REPLACE "=ON" "=OFF" with_qt "${no_qt}")

configure(on "${with_qt}" ON)
configure(text "" YES)
expect_same(true1 "${on}" "${text}")
configure(text "" 1 TRUE)
expect_same(true2 "${on}" "${text}")
configure(off "" OFF)
configure(text "" 0 NO FALSE)
expect_same(false "${off}" "${text}")

# ON and OFF must be different
set(patterns "CPACK_COMPONENTS_ALL [^\n]*documentation" "CPACK_COMPONENTS_ALL [^\n]*source" "_USE_GSL")
set(libraries cleed_core ftsmooth leed rfac search)
if(fortran)
    list(APPEND libraries phsh)
endif()
foreach(name IN LISTS libraries)
    set(pattern "/(${name}[.]dll|lib${name}[.](so|dylib))")
    list(APPEND patterns "${pattern}")
    if(static MATCHES "${pattern}" OR NOT static MATCHES "/lib${name}(Static)?[.]a")
        message(FATAL_ERROR "with BUILD_SHARED_LIBS=OFF there is no static library ${name}")
    endif()
endforeach()
foreach(name USE_OPENMP WITH_QT)       # as far as they are there
    if(on MATCHES "${name} = ON\n")
        list(APPEND patterns "${name} = ON\n")
    endif()
endforeach()
if(on MATCHES "WITH_QT = ON\n")
    list(APPEND patterns "CPACK_COMPONENTS_ALL [^\n]*gui")
endif()
# the commands of the compiler and of the linker, with make and ninja
string(REGEX MATCH "\n([^\n]*link[.]txt|build[.]ninja):\n.*" commands "${on}")
if(NOT commands STREQUAL "")
    list(APPEND patterns "-lgsl[^c]" "-lgslcblas")
endif()
foreach(pattern IN LISTS patterns)
    if(NOT on MATCHES "${pattern}")
        message(FATAL_ERROR "not found with ON: ${pattern}")
    endif()
    if(off MATCHES "${pattern}")
        message(FATAL_ERROR "found with OFF: ${pattern}")
    endif()
endforeach()

# the flags of OpenMP are only for the C files of the library leed, not for all compilers
foreach(name EXE SHARED)
    string(REGEX MATCH "CMAKE_${name}_LINKER_FLAGS = [^\n]*" flags "${on}")
    string(FIND "${off}" "${flags}\n" position)
    if(flags STREQUAL "" OR position EQUAL -1)
        message(FATAL_ERROR "with OpenMP: ${flags}")
    endif()
endforeach()

if(on MATCHES "OpenMP_C_FLAGS = ([^\n]+)\n")
    set(flags "${CMAKE_MATCH_1}")
    string(FIND "${commands}" "${flags}" position)
    if(NOT commands STREQUAL "" AND position EQUAL -1)
        message(FATAL_ERROR "the library leed is compiled without ${flags}")
    endif()
endif()

# all parts of the installation are in the packages, once
string(REGEX MATCH "CPACK_COMPONENTS_ALL \"([^\"]*)\"" components "${on}")
set(components "${CMAKE_MATCH_1}")
list(LENGTH components number)
list(REMOVE_DUPLICATES components)
list(LENGTH components count)
string(REGEX MATCHALL "CMAKE_INSTALL_COMPONENT STREQUAL \"[^\"]+\"" used "${on}")
list(REMOVE_DUPLICATES used)
list(LENGTH used parts)
if(NOT number EQUAL count OR parts LESS 6)
    message(FATAL_ERROR "parts of the packages: ${components}; used: ${used}")
endif()
foreach(part IN LISTS used)
    string(REGEX REPLACE "^.*\"(.+)\"$" "\\1" part "${part}")
    if(NOT part IN_LIST components)
        message(FATAL_ERROR "'${part}' is installed, but it is not in the packages: ${components}")
    endif()
endforeach()

if(NOT on MATCHES "CPACK_DEBIAN_PACKAGE_MAINTAINER \"[A-Za-z ]+ <[^ <>@]+@[^ <>@]+>\"")
    message(FATAL_ERROR "a Debian package needs a maintainer with an address")
endif()

# the tests can also be built without the optional programs
file(MAKE_DIRECTORY "${DIR}/build_tests")
list(TRANSFORM arguments REPLACE "/build$" "/build_tests")
execute_process(COMMAND ${CMAKE_COMMAND} ${arguments} -DBUILD_TESTING=ON -DBUILD_PATT=OFF -DWITH_PHASESHIFTS=OFF
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 0 OR NOT EXISTS "${DIR}/build_tests/tests/CTestTestfile.cmake")
    message(FATAL_ERROR "tests without patt and mkiv: '${code}' ${err}")
endif()
