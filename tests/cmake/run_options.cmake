# Configure a copy of the project several times in the same folder: 1, YES and TRUE mean the
# same as ON, 0, NO and FALSE the same as OFF, and nothing of ON is left with OFF. (A copy,
# because CMake writes files like src/include/leed_ver.h into the source.)
#
# Variables: SOURCE (top folder), DIR (working folder), GENERATOR, MAKE, CC, CXX
cmake_minimum_required(VERSION 3.16)

file(REMOVE_RECURSE "${DIR}")
foreach(name CMakeLists.txt CMakeModules COPYING ChangeLog.txt LICENSE.txt Readme.md VERSION
        cmake_uninstall.cmake.in src)
    file(COPY "${SOURCE}/${name}" DESTINATION "${DIR}/source"
        PATTERN "contrib" EXCLUDE PATTERN "cleed-gui" EXCLUDE PATTERN "mkiv-gui" EXCLUDE)
endforeach()
file(COPY "${SOURCE}/data/phase/ORIGINS.txt" DESTINATION "${DIR}/source/data/phase")
foreach(name examples/library examples/models/nicu tests)
    file(COPY "${SOURCE}/${name}/" DESTINATION "${DIR}/source/${name}")
endforeach()
unset(ENV{CMAKE_INSTALL_PREFIX})       # a new default in CMake 3.29 and later

# A package which is only as complete as needed here: the GNU Scientific Library
set(options BUILD_SHARED_LIBS INSTALL_DOC PACK_SOURCE USE_OPENMP WITH_GSL WITH_QT)
set(gsl "${DIR}/fake/lib")
file(WRITE "${gsl}/libgsl.a" "")
file(WRITE "${gsl}/libgslcblas.a" "")
set(arguments "-DGSL_LIBRARY=${gsl}/libgsl.a" "-DGSL_CBLAS_LIBRARY=${gsl}/libgslcblas.a")

list(APPEND arguments -S "${DIR}/source" -B "${DIR}/build" -G "${GENERATOR}" "-DCMAKE_C_COMPILER=${CC}"
    "-DCMAKE_CXX_COMPILER=${CXX}" -DBUILD_MKIV=OFF -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release)
if(MAKE)
    list(APPEND arguments "-DCMAKE_MAKE_PROGRAM=${MAKE}")
endif()

# CLEED does not build phaseshifts: no configure downloads or installs it. Scripts of others pass
# WITH_PHASESHIFTS, so OFF must be silent and ON must stop. Older versions downloaded the package
# if they found these programs and libraries, which are false here.
foreach(proxy http_proxy https_proxy HTTPS_PROXY all_proxy ALL_PROXY)
    set(ENV{${proxy}} "http://no-network.invalid:9")       # so that a download of a broken CLEED fails
endforeach()
unset(ENV{no_proxy})
unset(ENV{NO_PROXY})
set(tools "-DCYTHON=${CMAKE_COMMAND}" "-DF2PY_EXECUTABLE=${CMAKE_COMMAND}" "-DPYTHON_PIP_EXECUTABLE=${CMAKE_COMMAND}"
    "-DPYTHON_LIBRARY=${DIR}/fake/libpython.a" "-DPYTHON_INCLUDE_DIR=${DIR}/fake")
find_program(fortran NAMES gfortran)
if(fortran)
    list(APPEND tools "-DCMAKE_Fortran_COMPILER=${fortran}")
endif()

# phaseshifts(<folder> <exit code> <output> <arguments>...): configure in another build folder
function(phaseshifts folder result output)
    list(TRANSFORM arguments REPLACE "/build$" "/${folder}" OUTPUT_VARIABLE own)
    execute_process(COMMAND ${CMAKE_COMMAND} ${own} ${tools} ${ARGN}
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(REGEX REPLACE "[ \n]+" " " text "${out} ${err}")   # CMake breaks long messages
    set(${result} "${code}" PARENT_SCOPE)
    set(${output} "${text}" PARENT_SCOPE)
endfunction()

# USE_PHASESHIFTS was a second switch, which ran pip after the build
foreach(more -DUSE_PHASESHIFTS=OFF -DUSE_PHASESHIFTS=ON)
    phaseshifts(plain${more} code text ${more} --trace-expand "--trace-redirect=${DIR}/trace.txt")
    file(STRINGS "${DIR}/trace.txt" found REGEX "[(]DOWNLOAD |pip install")
    if(found)
        message(FATAL_ERROR "a configure (${more}) downloads or installs: ${found}")
    endif()
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "a plain configure (${more}): '${code}' ${text}")
    endif()
    file(READ "${DIR}/plain${more}/src/cmake_install.cmake" installed)
    if(installed MATCHES "/(lib)?phsh([.][a-z]+)?\"")
        message(FATAL_ERROR "a plain configure (${more}) installs phsh")
    endif()
endforeach()

foreach(value ON 1 YES TRUE)
    phaseshifts(on${value} code text -DWITH_PHASESHIFTS=${value})
    string(FIND "${text}" "python -m pip install \"phaseshifts>=1.0.1\"" install_command)
    if(code EQUAL 0 OR install_command EQUAL -1 OR NOT text MATCHES "CLEED no longer builds phaseshifts.*Python 3[.]9 or newer.*phsh --version.*https://phaseshifts[.]readthedocs[.]io")
        message(FATAL_ERROR "WITH_PHASESHIFTS=${value} must stop and say why: '${code}' ${text}")
    endif()
endforeach()
foreach(value OFF 0 NO FALSE)
    phaseshifts(off${value} code text -DWITH_PHASESHIFTS=${value})
    if(NOT code EQUAL 0 OR text MATCHES "not used by the project:.*WITH_PHASESHIFTS")
        message(FATAL_ERROR "WITH_PHASESHIFTS=${value} must be silent: '${code}' ${text}")
    endif()
endforeach()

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
configure(static "${no_qt}" OFF ON ON ON ON ON)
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

# all parts of the installation are in the packages, once, or they are left out on purpose
# (CMakeModules/CleedPackages.cmake): the internal libraries and header files, icons, and the folders with all examples
# and all phase shifts, because the packages only have the phase shifts of known origin
set(left_out associations examples explorer headers icons libraries phaseshifts)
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
    if(NOT part IN_LIST components AND NOT part IN_LIST left_out)
        message(FATAL_ERROR "'${part}' is installed, but it is not in the packages: ${components}")
    endif()
endforeach()
foreach(part IN LISTS left_out)
    if(part IN_LIST components)
        message(FATAL_ERROR "'${part}' must not be in the packages")
    endif()
endforeach()

if(NOT on MATCHES "CPACK_DEBIAN_PACKAGE_MAINTAINER \"[A-Za-z ]+ <[^ <>@]+@[^ <>@]+>\"")
    message(FATAL_ERROR "a Debian package needs a maintainer with an address")
endif()

# the tests can also be built without the optional programs
file(MAKE_DIRECTORY "${DIR}/build_tests")
list(TRANSFORM arguments REPLACE "/build$" "/build_tests" OUTPUT_VARIABLE tests)
execute_process(COMMAND ${CMAKE_COMMAND} ${tests} -DBUILD_TESTING=ON -DBUILD_PATT=OFF -DWITH_PHASESHIFTS=OFF
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 0 OR NOT EXISTS "${DIR}/build_tests/tests/CTestTestfile.cmake")
    message(FATAL_ERROR "tests without patt and mkiv: '${code}' ${err}")
endif()

# The licences of code from others are in the packages: MPIR for Windows, and the libraries of vcpkg in the program mkiv
# with the address of their source.
set(vcpkg "${DIR}/fake/vcpkg/x/share")
file(WRITE "${vcpkg}/tiff/copyright" "licence\n")
file(WRITE "${vcpkg}/tiff/vcpkg.spdx.json" "{\n  \"packages\": [\n    {\n      \"name\": \"tiff\",\n"
    "      \"downloadLocation\": \"NOASSERTION\",\n      \"name\": \"libtiff/libtiff\",\n"
    "      \"downloadLocation\": \"git+https://gitlab.com/libtiff/libtiff@v4.7.1\",\n    }\n  ]\n}\n")
file(WRITE "${vcpkg}/vcpkg-cmake/copyright" "a tool\n")
configure(text "-DBUILD_MKIV=ON;-DTIFF_LIBRARY=${gsl}/libgsl.a;-DTIFF_INCLUDE_DIR=${DIR}/fake;-DVCPKG_INSTALLED_DIR=${DIR}/fake/vcpkg;-DVCPKG_TARGET_TRIPLET=x"
    OFF)
file(READ "${DIR}/build/SOURCES.txt" sources)
if(NOT text MATCHES "RENAME \"tiff.txt\"" OR NOT text MATCHES "SOURCES[.]txt" OR text MATCHES "vcpkg-cmake"
        OR NOT sources MATCHES "\n\ntiff: git[+]https://gitlab.com/libtiff/libtiff@v4.7.1\n$")
    message(FATAL_ERROR "the licence or the source of libtiff is missing: ${sources}")
endif()
file(MAKE_DIRECTORY "${DIR}/build_windows")
list(TRANSFORM arguments REPLACE "/build$" "/build_windows" OUTPUT_VARIABLE windows)
execute_process(COMMAND ${CMAKE_COMMAND} ${windows} -DCMAKE_SYSTEM_NAME=Windows -DWITH_PHASESHIFTS=OFF -DWITH_QT=OFF
        -DCMAKE_C_COMPILER_WORKS=ON -DCMAKE_CXX_COMPILER_WORKS=ON -DCMAKE_RC_COMPILER=${CMAKE_COMMAND}
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
file(READ "${DIR}/build_windows/cmake_install.cmake" text)
file(READ "${DIR}/source/src/leed_nsym/MPIR.txt" licence)
if(NOT code EQUAL 0 OR NOT text MATCHES "/MPIR[.]txt\""
        OR NOT licence MATCHES "MPIR Library is free software.*GNU LESSER GENERAL PUBLIC LICENSE")
    message(FATAL_ERROR "the licence of MPIR is not in the package for Windows: '${code}' ${err}")
endif()

# A pre-release is not the release with the same numbers, for find_package and for pkg-config, but newer than 0.2.0.
file(WRITE "${DIR}/source/VERSION" "0.3.0-rc.1\n")
configure(text "" OFF)
foreach(line "CPACK_PACKAGE_FILE_NAME \"cleed-0.3.0-rc.1-" "CPACK_DEBIAN_PACKAGE_VERSION \"0.3.0~rc.1\"")
    string(FIND "${text}" "${line}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "a package of 0.3.0-rc.1 has another version: ${line} is missing")
    endif()
endforeach()
set(files "${DIR}/build/src/cleed_core")
macro(find_package_needs text major)            # as find_package(cleed <text> [EXACT])
    set(PACKAGE_FIND_VERSION "${text}")
    set(PACKAGE_FIND_VERSION_MAJOR "${major}")
    set(PACKAGE_VERSION_EXACT FALSE)
    include("${files}/cleed-config-version.cmake")
endmacro()
find_package_needs(0.3.0 0)
if(PACKAGE_VERSION_COMPATIBLE OR PACKAGE_VERSION_EXACT OR NOT PACKAGE_VERSION STREQUAL "0.3.0-rc.1")
    message(FATAL_ERROR "0.3.0-rc.1 is accepted as 0.3.0: ${PACKAGE_VERSION}")
endif()
find_package_needs(0.2.0 0)
if(NOT PACKAGE_VERSION_COMPATIBLE)
    message(FATAL_ERROR "0.3.0-rc.1 is not accepted for 0.2.0")
endif()
file(STRINGS "${files}/cleed_core.pc" version REGEX "^Version: ")
if(NOT version STREQUAL "Version: 0.3.0~rc.1")
    message(FATAL_ERROR "cleed_core.pc: ${version}")
endif()
find_program(PKG_CONFIG pkg-config)
if(PKG_CONFIG)
    execute_process(COMMAND "${PKG_CONFIG}" --version OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(ENV{PKG_CONFIG_PATH} "${files}")
    foreach(text "0;--exact-version=0.3.0~rc.1" "1;--exact-version=0.3.0" "1;--atleast-version=0.3.0" "0;--atleast-version=0.2.0")
        list(POP_FRONT text expected)
        if(version VERSION_LESS 1 AND text STREQUAL "--atleast-version=0.3.0")
            continue()                         # pkg-config 0.29 does not know "~", pkgconf does
        endif()
        execute_process(COMMAND "${PKG_CONFIG}" "${text}" cleed_core RESULT_VARIABLE code)
        if(NOT code EQUAL expected)
            message(FATAL_ERROR "pkg-config ${text}: ${code}")
        endif()
    endforeach()
endif()
