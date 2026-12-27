# CLEED - Computational Low Energy Electron Diffraction
# Copyright (C) 1994-2014 Georg Held
# Copyright (C) 2013-2014 Liam Deacon
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License along
# with this program; if not, write to the Free Software Foundation, Inc.,
# 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

cmake_minimum_required(VERSION 3.16)
MARK_AS_ADVANCED(CMAKE_BACKWARDS_COMPATIBILITY)
INCLUDE(InstallRequiredSystemLibraries)
# allow more human readable "if then else" constructs
SET(CMAKE_ALLOW_LOOSE_LOOP_CONSTRUCTS TRUE )
SET(CMAKE_COLOR_MAKEFILE ON)
SET(CMAKE_VERBOSE_MAKEFILE OFF)

# Find includes in corresponding build directories
set(CMAKE_INCLUDE_CURRENT_DIR ON)


##############################################################################
#                           Project section                                  #
##############################################################################

# Read version from VERSION file (single source of truth for semantic versioning)
IF(EXISTS "${CMAKE_SOURCE_DIR}/VERSION")
    FILE(READ "${CMAKE_SOURCE_DIR}/VERSION" CLEED_VERSION_STRING)
    STRING(STRIP "${CLEED_VERSION_STRING}" CLEED_VERSION_STRING)
    # Parse semantic version: MAJOR.MINOR.PATCH[-PRERELEASE]
    STRING(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)(-[a-zA-Z0-9.]+)?" CLEED_VERSION_MATCH "${CLEED_VERSION_STRING}")
    IF(CLEED_VERSION_MATCH)
        SET(CLEED_VERSION_MAJOR "${CMAKE_MATCH_1}")
        SET(CLEED_VERSION_MINOR "${CMAKE_MATCH_2}")
        SET(CLEED_VERSION_PATCH "${CMAKE_MATCH_3}")
        SET(CLEED_VERSION_PRERELEASE "${CMAKE_MATCH_4}")
    ELSE()
        MESSAGE(WARNING "VERSION file format invalid, using defaults")
        SET(CLEED_VERSION_MAJOR "0")
        SET(CLEED_VERSION_MINOR "1")
        SET(CLEED_VERSION_PATCH "0")
        SET(CLEED_VERSION_PRERELEASE "")
    ENDIF()
ELSE()
    MESSAGE(STATUS "VERSION file not found, using defaults")
    SET(CLEED_VERSION_MAJOR "0")
    SET(CLEED_VERSION_MINOR "1")
    SET(CLEED_VERSION_PATCH "0")
    SET(CLEED_VERSION_PRERELEASE "")
ENDIF()

SET(CLEED_VERSION "${CLEED_VERSION_MAJOR}.${CLEED_VERSION_MINOR}.${CLEED_VERSION_PATCH}${CLEED_VERSION_PRERELEASE}")
MESSAGE(STATUS "CLEED version: ${CLEED_VERSION}")

PROJECT(CLEED VERSION ${CLEED_VERSION_MAJOR}.${CLEED_VERSION_MINOR}.${CLEED_VERSION_PATCH} LANGUAGES C CXX)

# Default build type (Debug Release RelWithDebInfo MinSizeRel). With Debug and
# RelWithDebInfo some programs print additional output.
GET_PROPERTY(CLEED_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
IF("${CMAKE_BUILD_TYPE}" STREQUAL "" AND NOT CLEED_MULTI_CONFIG)
    SET(CMAKE_BUILD_TYPE "Release")
ENDIF()
SET(CMAKE_C_STANDARD 99)
SET(CMAKE_C_STANDARD_REQUIRED ON)

# The programs in the Python package (scikit-build-core sets SKBUILD) must also run on a computer without
# vcruntime140.dll, and the questions and answers about the GPL say that this file must not come with them. So they
# contain what they need of it. The mathematical functions stay those of ucrtbase.dll, a part of Windows, as in a
# normal build.
IF (SKBUILD AND MSVC)
    SET(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
    ADD_LINK_OPTIONS(/NODEFAULTLIB:libucrt.lib /DEFAULTLIB:ucrt.lib)
ENDIF ()

# WebAssembly: emcmake cmake -S . -B build, see doc/webassembly.rst
IF (EMSCRIPTEN)
    OPTION(WASM_FOR_WEB "Set to ON for programs in web pages, OFF for programs which run in Node" OFF)
    IF (WASM_FOR_WEB)
        SET(CMAKE_EXECUTABLE_SUFFIX ".js")
        SET(CLEED_WASM_FLAGS -sMODULARIZE=1 -sEXPORT_NAME=createProgram -sINVOKE_RUN=0
            -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=FS,ENV,callMain)
        # these programs do not start by themselves
        SET(BUILD_TESTING OFF CACHE BOOL "Build the testing tree." FORCE)
    ELSE ()
        # Node uses the files of the computer. Without a suffix the programs start directly in a shell.
        SET(CMAKE_EXECUTABLE_SUFFIX "")
        SET(CLEED_WASM_FLAGS -sNODERAWFS=1 -sSINGLE_FILE=1)
    ENDIF ()
    # Emscripten installs into its own files by default, and would lose its headers
    IF (CMAKE_INSTALL_PREFIX STREQUAL "${EMSCRIPTEN_SYSROOT}")
        SET(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Folder of the installation" FORCE)
    ENDIF ()
    # no libraries which are loaded later, and no threads
    SET_PROPERTY(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS FALSE)
    SET(USE_OPENMP OFF CACHE BOOL "Set to OFF to have single threaded executables" FORCE)
    # instructions for two numbers at a time (all browsers since 2023), 1.5 times faster
    ADD_COMPILE_OPTIONS(-msimd128)
    SET(CC_HAS_TUNE_NATIVE_FLAG FALSE CACHE INTERNAL "")       # has no meaning there
    SET(CXX_HAS_TUNE_NATIVE_FLAG FALSE CACHE INTERNAL "")
    ADD_LINK_OPTIONS(-sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4GB -sSTACK_SIZE=8MB -sEXIT_RUNTIME=1 ${CLEED_WASM_FLAGS})
ENDIF ()
INCLUDE(CTest)
SET(CPACK_PACKAGE_NAME "CLEED")
SET(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Automated Surface Structure determination from LEED-IV curves")
SET(CPACK_PACKAGE_VENDOR "Liam Deacon")
SET(CPACK_PACKAGE_CONTACT "https://github.com/Liam-Deacon/CLEED/issues")
SET(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE.txt")
SET(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/Readme.md")
IF (EXISTS "${CMAKE_SOURCE_DIR}/RELEASE_NOTES.txt")
    SET(CPACK_RESOURCE_FILE_NOTES "${CMAKE_SOURCE_DIR}/RELEASE_NOTES.txt")
ENDIF()
SET(CPACK_RESOURCE_FILE_CHANGELOG "${CMAKE_SOURCE_DIR}/ChangeLog.txt")
SET(CPACK_PACKAGE_VERSION_MAJOR "${CLEED_VERSION_MAJOR}")
SET(CPACK_PACKAGE_VERSION_MINOR "${CLEED_VERSION_MINOR}")
SET(CPACK_PACKAGE_VERSION_PATCH "${CLEED_VERSION_PATCH}")
SET(CPACK_PACKAGE_INSTALL_DIRECTORY "CLEED")
SET(CPACK_PACKAGE_INSTALL_REGISTRY_KEY 
"CLEED ${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")
SET(CPACK_PACKAGE_URL "http://www.reading.ac.uk/chemistry/about/staff/g-held.aspx")
# (a Debian package needs the name and the address of a person here)
SET(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_VENDOR} <Liam-Deacon@users.noreply.github.com>")
SET(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${CMAKE_PROJECT_NAME};ALL;/")

# Set the options file that needs to be included inside CMakeCPackOptions.cmake
#SET(CPACK_PROJECT_CONFIG_FILE "${CMAKE_BINARY_DIR}/CPackOptions.cmake") # File included at cpack time, once per generator after setting CPACK_GENERATOR to the actual generator being used; allows per-generator setting of CPACK_* variables at cpack time. ${PROJECT_BINARY_DIR}/CPackOptions.cmake

# Branch
SET(SOURCE_BRANCH "Development")
SET(LICENSE "")

# Project options
OPTION(WITH_PHASESHIFTS "Set to ON to download and integrate PhaseShifts Python package" ON)
OPTION(BUILD_SHARED_LIBS "Set to OFF to build static libraries" ON)
OPTION(USE_OPENMP "Set to OFF to have single threaded executables" ON)
OPTION(WITH_QT "Set to ON to build Qt app frontends" OFF)
OPTION(INSTALL_DOC "Set to OFF to skip build/install Documentation" ON)
OPTION(PACK_SOURCE "Set to ON to install and pack the source code too" OFF)
OPTION(WITH_GSL "Set to ON to use the GNU Scientific Library in csearch (not complete, does not compile yet)" OFF)
OPTION(WITH_BLAS "Set to ON to use a BLAS library (Accelerate, OpenBLAS) for products and inverses of large matrices" OFF)
IF (EMSCRIPTEN)
    OPTION(BUILD_MKIV "Build mkiv (needs libtiff)" OFF)
ELSE ()
    OPTION(BUILD_MKIV "Build mkiv (needs libtiff)" ON)
ENDIF ()
OPTION(BUILD_PATT "Build patt (drawings of LEED patterns)" ON)
OPTION(BUILD_SET_ENV "Build set_env embedded-Python executable (legacy)" OFF)

# Windows/MSVC doesn't have a separate libm; many subdirectories link against
# "m" for historical *nix builds, so make it a no-op CMake target on Windows.
IF (WIN32 AND NOT TARGET m)
    ADD_LIBRARY(m INTERFACE)
ENDIF()

# set cmake module path
IF (NOT CMAKE_MODULE_PATH)
    SET (CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/CMakeModules")
    #LIST (APPEND CMAKE_MODULE_PATH "${CMAKE_ROOT}/Modules")
ENDIF (NOT CMAKE_MODULE_PATH)

SET(EXTRA_COMPONENTS "")

IF (WITH_QT)
    # Prefer modern CMake Qt packages when available.
    FIND_PACKAGE(Qt6 COMPONENTS Core Gui Widgets Network Svg QUIET)
    IF (Qt6_FOUND)
        SET(CLEED_QT_MAJOR 6)
        SET(QT_VERSION "Qt6")
        SET(QT_LIBRARIES Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Svg)
    ELSE ()
        FIND_PACKAGE(Qt5 COMPONENTS Core Gui Widgets Network Svg QUIET)
        IF (Qt5_FOUND)
            SET(CLEED_QT_MAJOR 5)
            SET(QT_VERSION "Qt5")
            SET(QT_LIBRARIES Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Network Qt5::Svg)
        ELSE ()
            FIND_PACKAGE(Qt4 QUIET)
            IF (QT4_FOUND)
                SET(CLEED_QT_MAJOR 4)
                SET (QT_VERSION "Qt4")

                SET (QT_INCLUDE_MODULES "QtCore;QtGui;QtNetwork;QtSvg")
                FOREACH (QT_MODULE ${QT_INCLUDE_MODULES})
                    STRING(TOUPPER ${QT_MODULE} _upper_qt_module)
                    SET (QT_USE_${_upper_qt_module} ON)
                ENDFOREACH (QT_MODULE ${QT_INCLUDE_MODULES})

                # Apply fix for Windows Qt Library path problems...
                FOREACH (QT_MODULE ${QT_INCLUDE_MODULES})
                    IF (EXISTS QT_QMAKE_EXCUTABLE AND WIN32)
                        STRING(TOUPPER ${QT_MODULE} _upper_qt_module)
                        GET_FILENAME_COMPONENT(QT_DLL_DIR ${QT_QMAKE_EXECUTABLE} PATH)
                        IF (QT_${_upper_qt_module}_LIBRARY_DEBUG MATCHES "*NOTFOUND")
                            SET (QT_${_upper_qt_module}_LIBRARY_DEBUG
                                "${QT_DLL_DIR}/${_upper_qt_module}d4.dll"
                                CACHE STRING "" FORCE)
                        ENDIF ()
                        IF (QT_${_upper_qt_module}_LIBRARY_RELEASE MATCHES "*NOTFOUND")
                            SET (QT_${_upper_qt_module}_LIBRARY_RELEASE
                                "${QT_DLL_DIR}/${_upper_qt_module}4.dll"
                                CACHE STRING "" FORCE)
                        ENDIF ()
                    ENDIF (EXISTS QT_QMAKE_EXCUTABLE AND WIN32)
                ENDFOREACH (QT_MODULE ${QT_INCLUDE_MODULES})

                # Instruct CMake to run moc automatically when needed.
                SET(CMAKE_INCLUDE_CURRENT_DIR ON)
                INCLUDE(${QT_USE_FILE})
            ELSE ()
                MESSAGE(WARNING "Qt (Qt6/Qt5/Qt4) not found; disabling GUI targets. Configure with -DWITH_QT=OFF (default) to suppress this warning.")
                SET(WITH_QT OFF CACHE BOOL "Set to ON to build Qt app frontends" FORCE)
            ENDIF (QT4_FOUND)
        ENDIF (Qt5_FOUND)
    ENDIF (Qt6_FOUND)

    IF (WITH_QT)        # it is OFF now if there is no Qt
        LIST (APPEND EXTRA_COMPONENTS gui)
    ENDIF()
ENDIF ()

# Check whether to build open source version of CLEED
IF (WITH_GSL)
    set( GSL_FOUND OFF )
    set( GSL_CBLAS_FOUND OFF )

    FIND_LIBRARY(GSL_LIBRARY NAMES gsl)
    IF (GSL_LIBRARY)
        SET (WITH_GSL ON)
        ADD_DEFINITIONS(-D_USE_GSL)
        GET_FILENAME_COMPONENT(GSL_LIBRARY_DIR "${GSL_LIBRARY}" PATH)        
        LINK_DIRECTORIES("${GSL_LIBRARY_DIR}")
        IF (WIN32)
            INSTALL (FILES "${GSL_LIBRARY}" DESTINATION bin COMPONENT runtime)
        ENDIF (WIN32)
        FIND_LIBRARY(GSL_CBLAS_LIBRARY NAMES gslcblas)
        IF (GSL_CBLAS_LIBRARY)
            GET_FILENAME_COMPONENT(GSL_CBLAS_LIBRARY_DIR "${GSL_CBLAS_LIBRARY}" PATH)        
            LINK_DIRECTORIES("${GSL_CBLAS_LIBRARY_DIR}")
            IF (WIN32)
                INSTALL (FILES "${GSL_CBLAS_LIBRARY}" DESTINATION bin COMPONENT runtime)
            ENDIF (WIN32)            
        ENDIF()
    ELSE (GSL_LIBRARY)
        SET (WITH_GSL OFF)
    ENDIF (GSL_LIBRARY)
ENDIF()

##############################################################################
#                          Compiler section                                  #
##############################################################################

INCLUDE(CheckCCompilerFlag)
INCLUDE(CheckCXXCompilerFlag)

#test for ANDROID and look for stuff not relevant to android.
# if(NOT ANDROID)
# #jni is available by default on android
# find_package(JNI)
# include_directories(${JNI_INCLUDE_DIRS})
# endif()

# find java
FIND_PACKAGE(Java)
IF (Java_FOUND)
    INCLUDE (UseJava)
ENDIF()

# find Python libraries & commands
FIND_PACKAGE(PythonInterp)
FIND_PACKAGE(PythonLibs)
FIND_PROGRAM(PYTHON_PIP_EXECUTABLE pip)
FIND_PROGRAM(PYTHON_EASY_INSTALL easy_install)
FIND_PROGRAM(CYTHON NAMES cython cython.py)
FIND_PROGRAM(F2PY_EXECUTABLE NAMES f2py f2py.py)

# enable resource compiler (Windows only)
IF (WIN32)
    ENABLE_LANGUAGE(RC)
ENDIF()

# Set Warnings
IF (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR
    CMAKE_C_COMPILER_ID STREQUAL "Clang")
    SET(WARNINGS "-pedantic -Wall -Wextra -Wfloat-equal -Wshadow -Wwrite-strings")
    IF (PARANOID)
        SET (WARNINGS "${WARNINGS} -W -Wconversion -Wcast-qual -Wunreachable-code")
        SET (WARNINGS "${WARNINGS} -Wmissing-declarations -Wmissing-prototypes -Wstrict-prototypes")
    ENDIF (PARANOID)
    # set list of files to copy for running of program
    GET_FILENAME_COMPONENT(C_COMPILER_PARENT_DIR ${CMAKE_C_COMPILER} PATH)
    FILE (GLOB RUNTIME_LIBRARIES ${C_COMPILER_PARENT_DIR}/*.dll)
ELSEIF("${CMAKE_C_COMPILER_ID}" STREQUAL "MSVC")
    # Keep warnings high, but silence the most common "unused" noise in the
    # legacy C codebase so CI logs stay readable.
    SET(WARNINGS "/W4 /EHsc /wd4100 /wd4101")
    ADD_DEFINITIONS(-D_CRT_SECURE_NO_WARNINGS)
    ADD_DEFINITIONS(-D_CRT_NONSTDC_NO_WARNINGS)
    ADD_DEFINITIONS(-D_CRT_SECURE_NO_DEPRECATE)
    ADD_DEFINITIONS(-D_CRT_NONSTDC_NO_DEPRECATE)
    # Provide POSIX aliases used throughout legacy code.
    ADD_DEFINITIONS(-Dstrcasecmp=_stricmp -Dstrncasecmp=_strnicmp)
    SET(RUNTIME_LIBRARIES
        "C:/Program Files/Microsoft Visual Studio 9.0/VC/redist/x86/Microsoft.VC90.CRT/msvcm90.dll"
        "C:/Program Files/Microsoft Visual Studio 9.0/VC/redist/x86/Microsoft.VC90.CRT/msvcp90.dll"
        "C:/Program Files/Microsoft Visual Studio 9.0/VC/redist/x86/Microsoft.VC90.CRT/msvcr90.dll"
        "C:/Program Files/Microsoft Visual Studio 9.0/VC/redist/x86/Microsoft.VC90.CRT/Microsoft.VC90.CRT.manifest"
    )
ENDIF()

# Flags of the user or of a toolchain file follow those from here. As usual, CMake adds
# the flags of the build type (CMAKE_C_FLAGS_RELEASE) after them.
SET(CLEED_USER_C_FLAGS "${CMAKE_C_FLAGS}")
SET(CLEED_USER_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
IF (MSVC)
    # without the definitions which CMake adds by default: mkiv/tiffio.h uses other
    # types with _WINDOWS
    FOREACH (_flags CLEED_USER_C_FLAGS CLEED_USER_CXX_FLAGS)
        STRING(REGEX REPLACE "(^| )/DWIN32 /D_WINDOWS( |$)" "\\1\\2" ${_flags} "${${_flags}}")
    ENDFOREACH ()
ENDIF ()
SET(CMAKE_C_FLAGS "${WARNINGS}")
SET(CMAKE_CXX_FLAGS "${WARNINGS}")
IF (CMAKE_C_COMPILER_ID STREQUAL "GNU")
    # Otherwise GCC combines products and sums of different statements where the
    # processor can do this, and results depend on the optimisation.
    SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -ffp-contract=off")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ffp-contract=off")
ENDIF ()

IF (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR
    CMAKE_C_COMPILER_ID STREQUAL "Clang")
    
    # check compiler flags
    CHECK_C_COMPILER_FLAG(-fexceptions CC_HAS_EXCEPTIONS_FLAG)
    CHECK_C_COMPILER_FLAG(-fbounds-check CC_HAS_BOUNDS_CHECK_FLAG)
    CHECK_C_COMPILER_FLAG(-fstack-check CC_HAS_STACK_CHECK_FLAG)
    CHECK_C_COMPILER_FLAG(-g CC_HAS_G_FLAG)
    CHECK_C_COMPILER_FLAG(-g3 CC_HAS_G3_FLAG)
    CHECK_C_COMPILER_FLAG(-O0 CC_HAS_O0_FLAG)
    CHECK_C_COMPILER_FLAG(-O3 CC_HAS_O3_FLAG)
    CHECK_C_COMPILER_FLAG(-mfpmath=sse CC_HAS_FPMATH_SSE_FLAG)
    CHECK_C_COMPILER_FLAG(-ffast-math CC_HAS_FAST_MATH_FLAG)
    CHECK_C_COMPILER_FLAG(-funroll-loops CC_HAS_UNROLL_LOOPS_FLAG)
    CHECK_C_COMPILER_FLAG(-march=native CC_HAS_ARCH_NATIVE_FLAG)
    CHECK_C_COMPILER_FLAG(-mtune=native CC_HAS_TUNE_NATIVE_FLAG)
    CHECK_C_COMPILER_FLAG(-fdiagnostics-color=auto CC_HAS_DIAGNOSTICS_COLOR_FLAG)
        
    IF (CC_HAS_DIAGNOSTICS_COLOR_FLAG)
        SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fdiagnostics-color=auto")
    ENDIF (CC_HAS_DIAGNOSTICS_COLOR_FLAG)
    
    IF (CMAKE_BUILD_TYPE STREQUAL "Debug")
        IF (CC_HAS_O0_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0")
        ENDIF (CC_HAS_O0_FLAG)
    ENDIF (CMAKE_BUILD_TYPE STREQUAL "Debug")
    
    # use '-mtune=native' on all but 'MinSizeRel' build
    IF (NOT CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        IF (CC_HAS_TUNE_NATIVE_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mtune=native")
        ENDIF (CC_HAS_TUNE_NATIVE_FLAG)
    ENDIF (NOT CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    
    # add debugging options or else fast code optimisations for 'MinSizeRel' build
    IF (CMAKE_BUILD_TYPE STREQUAL "Debug" OR
        CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        # optimise for debugging
        IF (CC_HAS_EXCEPTIONS_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fexceptions")
        ENDIF (CC_HAS_EXCEPTIONS_FLAG)
            
        IF (CC_HAS_BOUNDS_CHECK_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fbounds-check")
        ENDIF (CC_HAS_BOUNDS_CHECK_FLAG)

        IF (CC_HAS_STACK_CHECK_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fstack-check")
        ENDIF (CC_HAS_STACK_CHECK_FLAG)
        
        IF (CC_HAS_G3_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g3")
        ELSEIF (CC_HAS_G_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g")
        ENDIF()
    
    ELSEIF (CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        # optimise for fast & lean code
        IF (CC_HAS_O3_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3")
            IF (CMAKE_C_FLAGS_MINSIZEREL STREQUAL "-Os -DNDEBUG") # default of CMake
                SET (CMAKE_C_FLAGS_MINSIZEREL "-DNDEBUG")
            ENDIF ()
        ENDIF (CC_HAS_O3_FLAG)
        
        IF (CC_HAS_FAST_MATH_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -ffast-math")
        ENDIF (CC_HAS_FAST_MATH_FLAG)
        
        IF (CC_HAS_UNROLL_LOOPS_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -funroll-loops")
        ENDIF (CC_HAS_UNROLL_LOOPS_FLAG)
        
        IF (CC_HAS_ARCH_NATIVE_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=native")
        ENDIF (CC_HAS_ARCH_NATIVE_FLAG)
        
        IF (CC_HAS_FPMATH_SSE_FLAG)
            SET (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mfpmath=sse")
        ENDIF (CC_HAS_FPMATH_SSE_FLAG)
    ENDIF()
    
ENDIF()

IF (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR
    CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    
    # check compiler flags
    CHECK_CXX_COMPILER_FLAG(-fexceptions CXX_HAS_EXCEPTIONS_FLAG)
    CHECK_CXX_COMPILER_FLAG(-fbounds-check CXX_HAS_BOUNDS_CHECK_FLAG)
    CHECK_CXX_COMPILER_FLAG(-fstack-check CXX_HAS_STACK_CHECK_FLAG)
    CHECK_CXX_COMPILER_FLAG(-g CXX_HAS_G_FLAG)
    CHECK_CXX_COMPILER_FLAG(-g3 CXX_HAS_G3_FLAG)
    CHECK_CXX_COMPILER_FLAG(-O0 CXX_HAS_O0_FLAG)
    CHECK_CXX_COMPILER_FLAG(-O3 CXX_HAS_O3_FLAG)
    CHECK_CXX_COMPILER_FLAG(-mfpmath=sse CXX_HAS_FPMATH_SSE_FLAG)
    CHECK_CXX_COMPILER_FLAG(-ffast-math CXX_HAS_FAST_MATH_FLAG)
    CHECK_CXX_COMPILER_FLAG(-funroll-loops CXX_HAS_UNROLL_LOOPS_FLAG)
    CHECK_CXX_COMPILER_FLAG(-march=native CXX_HAS_ARCH_NATIVE_FLAG)
    CHECK_CXX_COMPILER_FLAG(-mtune=native CXX_HAS_TUNE_NATIVE_FLAG)
    CHECK_CXX_COMPILER_FLAG(-std=c++11 CXX_HAS_STD_GNUXX11_FLAG)
    CHECK_CXX_COMPILER_FLAG(-fdiagnostics-color=auto CXX_HAS_DIAGNOSTICS_COLOR_FLAG)
        
    # IF (CXX_HAS_STD_GNUXX11_FLAG)
        # SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=gnu++11")
    # ENDIF(CXX_HAS_STD_GNUXX11_FLAG)
    
    IF (CXX_HAS_DIAGNOSTICS_COLOR_FLAG)
        SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fdiagnostics-color=auto")
    ENDIF (CXX_HAS_DIAGNOSTICS_COLOR_FLAG)
    
    IF (CMAKE_BUILD_TYPE STREQUAL "Debug")
        IF (CXX_HAS_O0_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0")
        ENDIF (CXX_HAS_O0_FLAG)
    ENDIF (CMAKE_BUILD_TYPE STREQUAL "Debug")
    
    # use '-mtune=native' on all but 'MinSizeRel' build
    IF (NOT CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        IF (CXX_HAS_TUNE_NATIVE_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mtune=native")
        ENDIF (CXX_HAS_TUNE_NATIVE_FLAG)
    ENDIF (NOT CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
    
    # add debugging options or else fast code optimisations for 'MinSizeRel' build
    IF (CMAKE_BUILD_TYPE STREQUAL "Debug" OR
        CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        # optimise for debugging
        IF (CXX_HAS_EXCEPTIONS_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fexceptions")
        ENDIF (CXX_HAS_EXCEPTIONS_FLAG)
            
        IF (CXX_HAS_BOUNDS_CHECK_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fbounds-check")
        ENDIF (CXX_HAS_BOUNDS_CHECK_FLAG)

        IF (CXX_HAS_STACK_CHECK_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fstack-check")
        ENDIF (CXX_HAS_STACK_CHECK_FLAG)
        
        IF (CXX_HAS_G3_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g3")
        ELSEIF (CXX_HAS_G_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
        ENDIF()
    
    ELSEIF (CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        # optimise for fast & lean code
        IF (CXX_HAS_O3_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3")
            IF (CMAKE_CXX_FLAGS_MINSIZEREL STREQUAL "-Os -DNDEBUG") # default of CMake
                SET (CMAKE_CXX_FLAGS_MINSIZEREL "-DNDEBUG")
            ENDIF ()
        ENDIF (CXX_HAS_O3_FLAG)
        
        IF (CXX_HAS_FAST_MATH_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ffast-math")
        ENDIF (CXX_HAS_FAST_MATH_FLAG)
        
        IF (CXX_HAS_UNROLL_LOOPS_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -funroll-loops")
        ENDIF (CXX_HAS_UNROLL_LOOPS_FLAG)
        
        IF (CXX_HAS_ARCH_NATIVE_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=native")
        ENDIF (CXX_HAS_ARCH_NATIVE_FLAG)
        
        IF (CXX_HAS_FPMATH_SSE_FLAG)
            SET (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mfpmath=sse")
        ENDIF (CXX_HAS_FPMATH_SSE_FLAG)
    ENDIF()
    
ENDIF()

SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${CLEED_USER_C_FLAGS}")
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${CLEED_USER_CXX_FLAGS}")

# FFLAGS depend on the compiler
if (Fortran_COMPILER_NAME MATCHES "gfortran*")  # gfortran
  set (CMAKE_Fortran_FLAGS_RELEASE "-funroll-all-loops -fno-f2c -O2")
  set (CMAKE_Fortran_FLAGS_DEBUG   "-fno-f2c -O0 -g")
elseif (Fortran_COMPILER_NAME MATCHES "ifort.*")  # ifort (untested)
  set (CMAKE_Fortran_FLAGS_RELEASE "-f77rtl -O3")
  set (CMAKE_Fortran_FLAGS_DEBUG   "-f77rtl -O0 -g")
elseif (Fortran_COMPILER_NAME MATCHES "g77")  # g77
  # set (CMAKE_Fortran_FLAGS_RELEASE "-funroll-all-loops -fno-f2c -O3 -m32")
  # set (CMAKE_Fortran_FLAGS_DEBUG   "-fno-f2c -O0 -g -m32")
else (Fortran_COMPILER_NAME MATCHES "gfortran*")
  message ("CMAKE_Fortran_COMPILER full path: " ${CMAKE_Fortran_COMPILER})
  message ("Fortran compiler: " ${Fortran_COMPILER_NAME})
  message ("No optimized Fortran compiler flags are known, we just try -O2...")
  set (CMAKE_Fortran_FLAGS_RELEASE "-O2")
  set (CMAKE_Fortran_FLAGS_DEBUG   "-O0 -g")
endif (Fortran_COMPILER_NAME MATCHES "gfortran*")

# BLAS library for products and inverses of large matrices
IF (WITH_BLAS)
    IF (DEFINED BLA_SIZEOF_INTEGER AND NOT BLA_SIZEOF_INTEGER EQUAL 4)
        MESSAGE(FATAL_ERROR "WITH_BLAS: CLEED needs a BLAS library with integers of 4 bytes")
    ENDIF ()
    SET(BLA_SIZEOF_INTEGER 4)
    FIND_PACKAGE(BLAS REQUIRED)
    # A library with integers of 8 bytes would read a negative number instead of 2,
    # and return 0. When cross compiling, set CLEED_CAN_USE_BLAS_EXITCODE=0 if the
    # library has integers of 4 bytes.
    INCLUDE(CheckCSourceRuns)
    IF (EMSCRIPTEN)
        SET(CMAKE_REQUIRED_LINK_OPTIONS -sALLOW_MEMORY_GROWTH=1)   # OpenBLAS needs it
    ENDIF ()
    SET(CLEED_BLAS_TEST "
        double ddot_(const int *, const double *, const int *, const double *, const int *);
        void cblas_dgemm(int, int, int, int, int, int, double, const double *, int,
                         const double *, int, double, double *, int);
        int main(void) {
            const int n[2] = {2, -1}, step[2] = {1, 0};
            const double a[2] = {1., 2.}, b[2] = {3., 4.};
            double sum = ddot_(n, a, step, b, step), c[1] = {0.};
            cblas_dgemm(101, 111, 111, 1, 1, 2, 1., a, 2, b, 1, 0., c, 1);
            return !(sum > 10.9 && sum < 11.1 && c[0] > 10.9 && c[0] < 11.1);
        }")
    SET(CMAKE_REQUIRED_LIBRARIES ${BLAS_LIBRARIES})
    UNSET(CLEED_CAN_USE_BLAS CACHE)                # the library may have changed
    CHECK_C_SOURCE_RUNS("${CLEED_BLAS_TEST}" CLEED_CAN_USE_BLAS)
    IF (NOT "${CLEED_CAN_USE_BLAS}" STREQUAL "1")
        # some systems have the C interface in a library of its own
        FIND_LIBRARY(CBLAS_LIBRARY cblas)
        IF (CBLAS_LIBRARY)
            SET(BLAS_LIBRARIES ${CBLAS_LIBRARY} ${BLAS_LIBRARIES})
            SET(CMAKE_REQUIRED_LIBRARIES ${BLAS_LIBRARIES})
            UNSET(CLEED_CAN_USE_BLAS CACHE)
            CHECK_C_SOURCE_RUNS("${CLEED_BLAS_TEST}" CLEED_CAN_USE_BLAS)
        ENDIF ()
    ENDIF ()
    UNSET(CMAKE_REQUIRED_LIBRARIES)
    UNSET(CMAKE_REQUIRED_LINK_OPTIONS)
    # (CMake leaves a text here if it could not run the program.)
    IF (NOT "${CLEED_CAN_USE_BLAS}" STREQUAL "1")
        MESSAGE(FATAL_ERROR "WITH_BLAS: CLEED cannot use ${BLAS_LIBRARIES}. "
            "It needs a library with integers of 4 bytes and the C interface (cblas_dgemm). "
            "If that is a library of its own, use -DBLAS_LIBRARIES=\"<path of libcblas>;<path of libblas>\". "
            "The reason is in ${CMAKE_BINARY_DIR}/CMakeFiles (CMakeConfigureLog.yaml or CMakeError.log).")
    ENDIF ()
    MESSAGE(STATUS "BLAS library: ${BLAS_LIBRARIES}")      # may be another one than expected
ENDIF ()

# OpenMP: only the library leed uses the flags. In CMAKE_EXE_LINKER_FLAGS they would also go to
# other compilers (Fortran), which may not know them.
IF (USE_OPENMP)
    FIND_PACKAGE(OpenMP COMPONENTS C)
    IF (OpenMP_C_FOUND)
        ADD_DEFINITIONS (-D_USE_OPENMP)
    ELSE ()
        SET (USE_OPENMP OFF)
    ENDIF ()
ENDIF(USE_OPENMP)

# definitions
IF( CMAKE_BUILD_TYPE STREQUAL "Debug" OR
    CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo" )
    ADD_DEFINITIONS(-DDEBUG)
ENDIF()
ADD_DEFINITIONS(-D_USE_MATH_DEFINES)

INCLUDE_DIRECTORIES ( ${PROJECT_SOURCE_DIR}/src/include)

# NOTE: Do not override CMake's default library search behavior (prefixes /
# suffixes). Previous overrides broke vcpkg-provided packages on Windows.
IF (UNIX AND NOT WIN32)
    SET (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lm")
    SET (CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -lm")
    SET (CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -lm")
ENDIF()

# MinGW can also link to a MS .lib
if(MSYS OR MINGW)
  set(CMAKE_EXTRA_LINK_EXTENSIONS ".lib") 
endif()

# create uninstall configuration file
CONFIGURE_FILE( "${PROJECT_SOURCE_DIR}/cmake_uninstall.cmake.in"
   "${PROJECT_BINARY_DIR}/cmake_uninstall.cmake"
   IMMEDIATE @ONLY 
)

# create uninstall target
ADD_CUSTOM_TARGET( uninstall "${CMAKE_COMMAND}" 
    -P "${PROJECT_BINARY_DIR}/cmake_uninstall.cmake" 
)

# display status message for important variables
get_directory_property(DEFINES COMPILE_DEFINITIONS)
IF (WIN32)
    SET (USERNAME "$ENV{USERNAME}")
ELSE (WIN32)
    SET (USERNAME "$ENV{USER}")
ENDIF(WIN32)
SITE_NAME(HOSTNAME)
SET (PREAMBLE "CMake configuration log generated by ${USERNAME} on ${HOSTNAME}")
MESSAGE( STATUS )
MESSAGE( STATUS "-------------------------------------------------------------------------------" )
MESSAGE( STATUS "BUILD_SHARED_LIBS = ${BUILD_SHARED_LIBS}" )
MESSAGE( STATUS "CMAKE_INSTALL_PREFIX = ${CMAKE_INSTALL_PREFIX}" )
MESSAGE( STATUS "CMAKE_INCLUDE_PATH = ${CMAKE_INCLUDE_PATH}" )
MESSAGE( STATUS "CMAKE_LIBRARY_PATH = ${CMAKE_LIBRARY_PATH}" )
MESSAGE( STATUS "CMAKE_MODULE_PATH = ${CMAKE_MODULE_PATH}" )
MESSAGE( STATUS "CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}" )
MESSAGE( STATUS "CMAKE_SYSTEM = ${CMAKE_SYSTEM}" )
MESSAGE( STATUS "CMAKE_SYSTEM_PROCESSOR = ${CMAKE_SYSTEM_PROCESSOR}" )
MESSAGE( STATUS "CMAKE_C_COMPILER = ${CMAKE_CXX_COMPILER}" )
MESSAGE( STATUS "CMAKE_CXX_COMPILER = ${CMAKE_CXX_COMPILER}" )
MESSAGE( STATUS "CMAKE_Fortran_COMPILER = ${CMAKE_Fortran_COMPILER}" )
MESSAGE( STATUS "Java_JAVAC_EXECUTABLE = ${Java_JAVAC_EXECUTABLE}" )
MESSAGE( STATUS "CMAKE_AR =  ${CMAKE_AR}" )
MESSAGE( STATUS "CMAKE_RANLIB =  ${CMAKE_RANLIB}" )
MESSAGE( STATUS "CMAKE_C_FLAGS = ${CMAKE_C_FLAGS}" )
MESSAGE( STATUS "CMAKE_CXX_FLAGS = ${CMAKE_CXX_FLAGS}" )
IF (CMAKE_BUILD_TYPE)
    STRING(TOUPPER ${CMAKE_BUILD_TYPE} _cmake_build_type_ )
    MESSAGE (STATUS "CMAKE_C_FLAGS_${_cmake_build_type_} = ${CMAKE_C_FLAGS_${_cmake_build_type_}}")
    MESSAGE (STATUS "CMAKE_CXX_FLAGS_${_cmake_build_type_} = ${CMAKE_CXX_FLAGS_${_cmake_build_type_}}")
ENDIF ()
MESSAGE( STATUS "CMAKE_EXE_LINKER_FLAGS = ${CMAKE_EXE_LINKER_FLAGS}")
MESSAGE( STATUS "CMAKE_MODULE_LINKER_FLAGS = ${CMAKE_MODULE_LINKER_FLAGS}")
MESSAGE( STATUS "CMAKE_SHARED_LINKER_FLAGS = ${CMAKE_SHARED_LINKER_FLAGS}")
MESSAGE( STATUS "CMAKE_C_COMPILER_VERSION = ${CMAKE_C_COMPILER_VERSION}" )
MESSAGE( STATUS "CMAKE_CXX_COMPILER_VERSION = ${CMAKE_CXX_COMPILER_VERSION}" )
MESSAGE( STATUS "COMPILE_DEFINITIONS = ${DEFINES}" )
MESSAGE( STATUS "INSTALL_DOC = ${INSTALL_DOC}" )
MESSAGE( STATUS "WITH_PHASESHIFTS = ${WITH_PHASESHIFTS}" )
MESSAGE( STATUS "WITH_QT = ${WITH_QT}")
MESSAGE( STATUS "WITH_BLAS = ${WITH_BLAS}" )
MESSAGE( STATUS "USE_OPENMP = ${USE_OPENMP}" )
IF (PYTHONLIBS_FOUND)
    MESSAGE( STATUS "PYTHON_INCLUDE_DIRS = ${PYTHON_INCLUDE_DIRS}")
    MESSAGE( STATUS "PYTHON_INCLUDE_PATH = ${PYTHON_INCLUDE_PATH}")
    MESSAGE( STATUS "PYTHON_LIBRARIES = ${PYTHON_LIBRARIES}")
    MESSAGE( STATUS "PYTHONLIBS_VERSION_STRING = ${PYTHONLIBS_VERSION_STRING}")
ENDIF (PYTHONLIBS_FOUND)
IF (CYTHON_EXECUTABLE)
    MESSAGE( STATUS "CYTHON_EXECUTABLE = ${CYTHON_EXECUTABLE}")
ENDIF (CYTHON_EXECUTABLE)
IF (WITH_PHASESHIFTS)
    MESSAGE (STATUS "PYTHON_PIP_EXECUTABLE = ${PYTHON_PIP_EXECUTABLE}" )
ENDIF (WITH_PHASESHIFTS)
IF (F2PY_EXECUTABLE)
    MESSAGE (STATUS "F2PY_EXECUTABLE = ${F2PY_EXECUTABLE}")
ENDIF (F2PY_EXECUTABLE)

IF (WITH_QT)
    MESSAGE (STATUS "QT_QMAKE_EXECUTABLE = ${QT_QMAKE_EXECUTABLE}")
    IF(CMAKE_BUILD_TYPE STREQUAL "Debug" OR CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        MESSAGE (STATUS "QT_QTCORE_LIBRARY_DEBUG = ${QT_QTCORE_LIBRARY_DEBUG}" )
        MESSAGE (STATUS "QT_QTGUI_LIBRARY_DEBUG = ${QT_QTGUI_LIBRARY_DEBUG}" )
        MESSAGE (STATUS "QT_QTNETWORK_LIBRARY_DEBUG = ${QT_QTNETWORK_LIBRARY_DEBUG}" )
    ELSE()
        MESSAGE (STATUS "QT_QTCORE_LIBRARY_RELEASE = ${QT_QTCORE_LIBRARY_RELEASE}" )
        MESSAGE (STATUS "QT_QTGUI_LIBRARY_RELEASE = ${QT_QTGUI_LIBRARY_RELEASE}" )
        MESSAGE (STATUS "QT_QTNETWORK_LIBRARY_RELEASE = ${QT_QTNETWORK_LIBRARY_RELEASE}" )
    ENDIF()
    #MESSAGE (STATUS "QT_INCLUDES = ${QT_INCLUDES}")
    #MESSAGE (STATUS "QT_LIBRARIES = ${QT_LIBRARIES}")
ENDIF (WITH_QT)
IF (USE_OPENMP)
    MESSAGE (STATUS "OpenMP_C_FLAGS = ${OpenMP_C_FLAGS}" )
ENDIF (USE_OPENMP)
IF (WITH_GSL)
    MESSAGE(STATUS "GSL_LIBRARY = ${GSL_LIBRARY}")
    IF (GSL_CBLAS_LIBRARY)
        MESSAGE(STATUS "GSL_CBLAS_LIBRARY = ${GSL_CBLAS_LIBRARY}")
    ENDIF (GSL_CBLAS_LIBRARY)
ENDIF (WITH_GSL)

MESSAGE( STATUS )
MESSAGE( STATUS "Change a value with: cmake -D<Variable>=<Value>" )
MESSAGE( STATUS "-------------------------------------------------------------------------------" )
MESSAGE( STATUS )

#CHECK_INCLUDE_FILES(CheckIncludeFiles)
#CHECK_INCLUDE_FILES(malloc.h HAVE_MALLOC_H)

##############################################################################
#                         Packaging section                                  #
##############################################################################
# installed programs find the libraries in ../lib, wherever the folder is moved to
IF (APPLE)
    LIST(PREPEND CMAKE_INSTALL_RPATH "@loader_path/../lib")
ELSEIF (UNIX)
    LIST(PREPEND CMAKE_INSTALL_RPATH "$ORIGIN/../lib")
ENDIF ()

# commit and date for the files of the programs
INCLUDE("${PROJECT_SOURCE_DIR}/CMakeModules/CleedRevision.cmake")

ADD_SUBDIRECTORY(src)
IF (EMSCRIPTEN AND WASM_FOR_WEB)
    # each program has two files, CMake only installs the .js file
    SET(web_programs cleed cleed_nsym cleed_sym crfac csearch latt ftsmooth debye caoi_leed caoi_rfac)
    IF (BUILD_PATT)
        LIST(APPEND web_programs patt)
    ENDIF ()
    FOREACH(program ${web_programs})
        INSTALL(FILES $<TARGET_FILE_DIR:${program}>/${program}.wasm DESTINATION bin COMPONENT runtime)
    ENDFOREACH()
ENDIF ()

IF (BUILD_TESTING)
    ADD_SUBDIRECTORY(tests)
ENDIF()

IF (USE_PHASESHIFTS STREQUAL "ON")
    IF (NOT PYTHON_PIP_EXECUTABLE STREQUAL "PYTHON_PIP-NOTFOUND")
        ADD_CUSTOM_COMMAND (TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND pip install phaseshifts
            COMMENT "Install Python phaseshift package using pip"
        )
    ENDIF (NOT PYTHON_PIP STREQUAL "PYTHON_PIP-NOTFOUND")
ENDIF (USE_PHASESHIFTS STREQUAL "ON")

# install documents
IF (INSTALL_DOC)
    LIST (APPEND EXTRA_COMPONENTS "documentation")
    FILE(GLOB_RECURSE DOCUMENTS  RELATIVE ${PROJECT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/doc/*.pdf)
    INSTALL(FILES ${DOCUMENTS} DESTINATION doc COMPONENT documentation)
    
    FILE(GLOB_RECURSE MAN_PAGES RELATIVE ${PROJECT_SOURCE_DIR} 
        ${PROJECT_SOURCE_DIR}/man/*.*)
    INSTALL(FILES ${MAN_PAGES} DESTINATION man COMPONENT documentation)

    SET (CPACK_COMPONENT_DOCUMENTATION_DISPLAY_NAME "Documentation")
ENDIF (INSTALL_DOC)

IF (WIN32)
    # ============ BUILD SETTINGS FOR WINDOWS ============
    # ============ USING VISUAL STUDIO 2008 ============
    # /Od -> disable optimization
    # /W3 -> warning level
    # /ZI -> program database for edit & continue
    # /Gm -> enable minimal rebuild
    # /RTC1 -> runtime checks: stack frames + uninitialized variables
    # /MTd -> Multi-threaded Debug
    
    # Given this bug in the NMake generator related to 'manifest files' in CMake 2.6
    # http://www.cmake.org/Bug/view.php?id=7222
    # it is recommended to use CMake 2.4.7 in Windows, so that both the
    # application and the installer can be built from the command line.

    # SET(CMAKE_CXX_FLAGS_DEBUG "/RTC1 /Gm /MTd /ZI /W3 /Od")
    #SET(CMAKE_CXX_FLAGS_RELEASE "/RTC1 /Gm /MT /Zi")
    #SET(CMAKE_EXE_LINKER_FLAGS "/MACHINE:X86 /DYNAMICBASE:NO /MANIFEST:NO /LTCG")
    
    # This sets up the exe icon for windows under mingw.
    IF (MINGW)
        SET(CMAKE_RC_COMPILER_INIT windres)
        ENABLE_LANGUAGE(RC)
        SET(CMAKE_RC_COMPILE_OBJECT
            "<CMAKE_RC_COMPILER> -O coff <DEFINES> -i <SOURCE> -o <OBJECT>")
    ENDIF (MINGW)

    # There is a bug in NSI that does not handle full unix paths properly. Make
    # sure there is at least one set of four (4) backlasshes.
    SET(CPACK_PACKAGE_ICON "${PROJECT_SOURCE_DIR}\\\\src\\\\res\\\\CLEED.ico")
    SET(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\cleed_nsym.exe")
    SET(CPACK_NSIS_HELP_LINK "http://www.reading.ac.uk/web/FILES/chemistry/Georg_Held_LEED_Description.pdf")
    SET(CPACK_NSIS_URL_INFO_ABOUT "http://www.reading.ac.uk/web/FILES/chemistry/Georg_Held_LEED_Description.pdf")
    SET(CPACK_NSIS_CONTACT "${CPACK_PACKAGE_CONTACT}")
    SET(CPACK_NSIS_MODIFY_PATH ON)
    # SET(CPACK_PACKAGE_EXECUTABLES "cleed-gui;cleed-gui")
    SET(CPACK_GENERATOR "NSIS;ZIP")
    SET(CPACK_NSIS_DISPLAY_NAME "CLEED")
    SET(CPACK_NSIS_INSTALLER_ICON_CODE "")
    SET(CPACK_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}")
    
ELSE (WIN32)

    IF (UNIX)
        IF (APPLE)
            # ============ BUILD SETTINGS FOR MAC ============
            # ============ USING MAKEFILE ============
            # This information is needed to compile the GUI application as a "bundle".
            # Info on how to use OSX frameworks taken from
            # http://www.vtk.org/Wiki/CMake:HowToUseExistingOSXFrameworks
        
            # Header files are located in these directories
            INCLUDE_DIRECTORIES (
                /usr/local/include/cleed/../ # Somehow the tests won't build if not specified like this!
            )
        
            # Libraries are located in these directories
            LINK_DIRECTORIES (/usr/local/lib/)

            ENABLE_TESTING()
            #ADD_TEST(cleed ${CMAKE_CURRENT_BINARY_DIR}/cleedtest)
            
            SET(CPACK_PACKAGE_INSTALL_DIRECTORY "cleed ${CMake_VERSION_MAJOR}.${CMake_VERSION_MINOR}")
            SET(CPACK_PACKAGE_EXECUTABLES "cleed;cleed")
            SET(CPACK_GENERATOR "TGZ")
            
            # `install_files()` was removed from CMake; keep runtime library installs
            # in the relevant per-platform targets instead.
        
        ELSE (APPLE)
            # ============ BUILD SETTINGS FOR LINUX ============
            # ============ USING MAKEFILE ============
            SET(EXTRA_LIBS
                pthread
            )
            # Header files are located in these directories
            INCLUDE_DIRECTORIES (
                "/usr/local/include/"
                "/usr/include"
            )
        
            # Libraries are located in these directories
            LINK_DIRECTORIES (
                "/usr/local/lib/"
                "/usr/X11R6/lib/"
            )
            
            ADD_DEFINITIONS(
                -DLINUX
            )
        
            SET (CPACK_GENERATOR "TGZ;STGZ")  
        
            IF (CMAKE_SYSTEM_NAME MATCHES "Linux")
                # Debian packaging (optional; module may not exist in-tree yet)
                IF (EXISTS "${CMAKE_MODULE_PATH}/DpkgBuild.cmake")
                    INCLUDE ("${CMAKE_MODULE_PATH}/DpkgBuild.cmake")
                ELSE()
                    SET(DPKG_FOUND OFF)
                ENDIF()
                
                IF(DPKG_FOUND AND NOT WIN32)
                    SET(CPACK_GENERATOR "${CPACK_GENERATOR};DEB")
                    SET(CPACK_DEBIAN_PACKAGE_NAME ${CPACK_PACKAGE_NAME})
                    SET(CPACK_DEBIAN_PACKAGE_VERSION ${CPACK_PACKAGE_VERSION})
                    SET(CPACK_DEBIAN_PACKAGE_DESCRIPTION ${CPACK_PACKAGE_DESCRIPTION_SUMMARY})
                    SET(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
                    SET(CPACK_DEBIAN_PACKAGE_DEBUG ON)
                    SET(CPACK_DEBIAN_PACKAGE_DEPENDS ${PACKAGE_REQUIRES})
                    SET(CPACK_DEBIAN_PACKAGE_DEPENDS "libtiff ( >= 3.0 ), libpng, libz") # Specify dependencies here
                    SET(CPACK_DEBIAN_PACKAGE_SUGGESTS "ImageMagick, Python")
                    SET(CPACK_SET_DESTDIR TRUE)
                ENDIF(DPKG_FOUND AND NOT WIN32)
                
                # RPM packaging (optional; module may not exist in-tree yet)
                IF (EXISTS "${CMAKE_MODULE_PATH}/RpmBuild.cmake")
                    INCLUDE ("${CMAKE_MODULE_PATH}/RpmBuild.cmake")
                ELSE()
                    SET(RPM_FOUND OFF)
                ENDIF()
                
                IF (RPM_FOUND AND NOT WIN32)
                    SET(CPACK_GENERATOR "${CPACK_GENERATOR};RPM")
                    SET(CPACK_RPM_PACKAGE_NAME ${CPACK_PACKAGE_NAME})
                    SET(CPACK_RPM_PACKAGE_VERSION ${CPACK_PACKAGE_VERSION})
                    SET(CPACK_RPM_PACKAGE_DESCRIPTION ${CPACK_PACKAGE_DESCRIPTION_SUMMARY})
                    SET(CPACK_RPM_PACKAGE_MAINTAINER "${CPACK_PACKAGE_VENDOR} <${CPACK_PACKAGE_CONTACT}>")
                    SET(CPACK_RPM_PACKAGE_PRIORITY "optional")
                    SET(CPACK_RPM_PACKAGE_LICENSE "${LICENSE}")
                    SET(CPACK_RPM_PACKAGE_DEBUG ON)
                    SET(CPACK_RPM_PACKAGE_REQUIRES ${PACKAGE_REQUIRES})
                    SET(CPACK_RPM_PACKAGE_REQUIRES "libtiff ( >= 3.0 ), libpng, libz") # Specify dependencies here
                    SET(CPACK_SET_DESTDIR TRUE)
                    SET(CPACK_RPM_PACKAGE_SUGGESTS "ImageMagick, Python")
                    SET(CPACK_RPM_PACKAGE_URL "${CPACK_PACKAGE_URL}")
                ENDIF (RPM_FOUND AND NOT WIN32)
                
            ENDIF (CMAKE_SYSTEM_NAME MATCHES "Linux")
        
            ENABLE_TESTING()

        ENDIF (APPLE)
    ENDIF (UNIX)
ENDIF (WIN32)

# install include files for external library use
INSTALL ( DIRECTORY "${PROJECT_SOURCE_DIR}/src/include" DESTINATION . 
    COMPONENT headers
    PATTERN "*~" EXCLUDE PATTERN "*CVS*" EXCLUDE 
    PATTERN "*.bak" EXCLUDE PATTERN "*.in" EXCLUDE
    # these two would hide the headers of the system in programs which use the folder
    PATTERN "strings.h" EXCLUDE PATTERN "malloc.h" EXCLUDE)

# setup file associations and desktop icons
IF (UNIX AND NOT APPLE)
    INSTALL ( DIRECTORY "${PROJECT_SOURCE_DIR}/share" DESTINATION . COMPONENT associations
        PATTERN "*~" EXCLUDE PATTERN "*CVS*" EXCLUDE PATTERN "*.bak" EXCLUDE)
    SET (CPACK_COMPONENT_ASSOCIATIONS_DISPLAY_NAME "File Associations")
    LIST (APPEND EXTRA_COMPONENTS "associations")
ELSEIF(WIN32)
    FILE(GLOB EXTRA_DIST "${PROJECT_SOURCE_DIR}/data/win32/dist/*.*")
    INSTALL (FILES 
        ${EXTRA_DIST}
        DESTINATION bin 
        COMPONENT runtime
    )

    INSTALL (DIRECTORY "${PROJECT_SOURCE_DIR}/data/win32/icons" DESTINATION . COMPONENT icons)
    SET (CPACK_COMPONENT_ICONS_DISPLAY_NAME "Icons")
    SET (CPACK_COMPONENT_ICONS_GROUP_NAME "extra")
    LIST (APPEND EXTRA_COMPONENTS "icons")
    
    INSTALL (DIRECTORY "${PROJECT_SOURCE_DIR}/data/templates" DESTINATION . COMPONENT explorer)
    SET (CPACK_COMPONENT_EXPLORER_DISPLAY_NAME "Input file templates")
    SET (CPACK_COMPONENT_EXPLORER_GROUP_NAME "extra")
    LIST (APPEND EXTRA_COMPONENTS "explorer")
    
    SET (CPACK_COMPONENT_GROUP_EXTRA_DISPLAY_NAME "Extra Components") 
    SET (CPACK_COMPONENT_GROUP_EXTRA_EXPANDED ON)
ENDIF ()

INSTALL (DIRECTORY "${PROJECT_SOURCE_DIR}/examples" DESTINATION . COMPONENT examples)
INSTALL (DIRECTORY "${PROJECT_SOURCE_DIR}/data/phase" DESTINATION . COMPONENT phaseshifts)

# The Python package on PyPI only has the phase shifts with a known origin and licence
IF (SKBUILD)
    FILE(STRINGS "${PROJECT_SOURCE_DIR}/data/phase/ORIGINS.txt" _lines REGEX "^[^ ]+\\.phs +\\|")
    FOREACH (_line ${_lines})
        STRING(REGEX REPLACE " .*" "" _name "${_line}")
        INSTALL (FILES "${PROJECT_SOURCE_DIR}/data/phase/${_name}" DESTINATION phase COMPONENT python)
    ENDFOREACH ()
    INSTALL (FILES "${PROJECT_SOURCE_DIR}/data/phase/ORIGINS.txt" DESTINATION phase COMPONENT python)
ENDIF ()

# include source code in package if desired
IF (PACK_SOURCE)
    INSTALL (DIRECTORY "${PROJECT_SOURCE_DIR}/src" DESTINATION . COMPONENT source)
    SET (CPACK_COMPONENT_SOURCE_DISPLAY_NAME "Source Code")
    LIST (APPEND EXTRA_COMPONENTS "source")
ENDIF (PACK_SOURCE)

# specify CPack components
SET (CPACK_COMPONENTS_ALL 
    runtime applications examples phaseshifts libraries headers)
SET (CPACK_COMPONENT_RUNTIME_DISPLAY_NAME "CLEED Runtime")
SET (CPACK_COMPONENT_RUNTIME_REQUIRED ON)
SET (CPACK_COMPONENT_APPLICATIONS_DISPLAY_NAME "Scripts for the environment")
SET (CPACK_COMPONENT_HEADERS_DISPLAY_NAME "C/C++ Headers")
SET (CPACK_COMPONENT_LIBRARIES_DISPLAY_NAME "Static Libraries")
SET (CPACK_COMPONENT_EXAMPLES_DISPLAY_NAME "Examples")
SET (CPACK_COMPONENT_PHASESHIFTS_DISPLAY_NAME "Phase Shifts Data")
SET (CPACK_COMPONENT_GUI_DISPLAY_NAME "GUI (experimental)")

# add extra components
FOREACH(COMPONENT ${EXTRA_COMPONENTS})
    LIST (APPEND CPACK_COMPONENTS_ALL ${COMPONENT})
ENDFOREACH()

INCLUDE(InstallRequiredSystemLibraries)

# Hack to force 'CMAKE_*' variables at CMake configuration time
SET (DOLLAR "$")
SET (CPACK "@CPACK")
SET (AT "@")
CONFIGURE_FILE("${CMAKE_SOURCE_DIR}/CMakeModules/NSIS.template.cmake.in"
    "${CMAKE_BINARY_DIR}/NSIS.template.in" @ONLY)
# configure CPack - doesn't appear to work...
CONFIGURE_FILE("${CMAKE_SOURCE_DIR}/CPackOptions.cmake.in"
    "${CMAKE_BINARY_DIR}/CPackOptions.cmake" @ONLY)
INCLUDE(CPack)

#INCLUDE(CreateConfigLog)
