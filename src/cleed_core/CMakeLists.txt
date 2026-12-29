# The R factor as a library (src/include/cleed_core.h). It contains the functions of crfac which do not read files.
set(core_SRCS cleed_curve.c cleed_rfactor.c)
foreach(_file crflorentz crfmklide crfmklist crfprepare crfr1 crfr2 crfrb crfrmin crfrp crfrs crfsort crfspline crfsplint)
    list(APPEND core_SRCS "${PROJECT_SOURCE_DIR}/src/rfac/${_file}.c")
endforeach()

option(CLEED_CORE_SHARED "Build the shared library cleed_core also if all other libraries are static" OFF)
option(CLEED_CORE_STATIC "Install the static library cleed_core" ON)
set(CLEED_CORE_LIBDIR lib CACHE STRING "Folder for the library cleed_core, for example lib64 in an RPM package")

file(STRINGS "${PROJECT_SOURCE_DIR}/src/include/cleed_core.h" _abi REGEX "^#define CLEED_CORE_ABI [0-9]+$")
string(REGEX REPLACE ".* " "" _abi "${_abi}")

set(_targets cleed_coreStatic)
# not for WebAssembly, which has no shared libraries. Python always needs it (SKBUILD, see pyproject.toml).
if((BUILD_SHARED_LIBS OR CLEED_CORE_SHARED OR SKBUILD) AND NOT EMSCRIPTEN)
    list(APPEND _targets cleed_core)
    add_library(cleed_core SHARED ${core_SRCS})
    target_compile_definitions(cleed_core PRIVATE CLEED_CORE_BUILD)
    set_target_properties(cleed_core PROPERTIES VERSION "${_abi}.${PROJECT_VERSION}" SOVERSION "${_abi}")
endif()
add_library(cleed_coreStatic STATIC ${core_SRCS})
set_target_properties(cleed_coreStatic PROPERTIES EXPORT_NAME cleed_core_static)
if(NOT WIN32)
    set_target_properties(cleed_coreStatic PROPERTIES OUTPUT_NAME cleed_core)
endif()

foreach(_target ${_targets})
    target_compile_definitions(${_target} PRIVATE CLEED_CORE_VERSION="${CLEED_VERSION}" CLEED_QUIET)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")  # -ffast-math removes the checks for nan
        target_compile_options(${_target} PRIVATE -fno-fast-math)
    endif()
    target_include_directories(${_target} PUBLIC
        "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/include>" "$<INSTALL_INTERFACE:include>")
    set_target_properties(${_target} PROPERTIES C_VISIBILITY_PRESET hidden)
    if(NOT WIN32)
        target_link_libraries(${_target} PRIVATE m)
    endif()
endforeach()

# What a program of another project needs: find_package(cleed CONFIG) or pkg-config, see doc/library.rst. All paths are
# relative, so the folder of the installation can be moved. Component "runtime" is for the programs and for Python.
set(_cmake "${CLEED_CORE_LIBDIR}/cmake/cleed")
set(CLEED_CORE_PC_LIBRARY cleed_core)
if(TARGET cleed_core)
    install(TARGETS cleed_core EXPORT cleed-shared
        RUNTIME DESTINATION bin COMPONENT runtime
        LIBRARY DESTINATION "${CLEED_CORE_LIBDIR}" COMPONENT runtime
        ARCHIVE DESTINATION "${CLEED_CORE_LIBDIR}" COMPONENT development)
    install(EXPORT cleed-shared NAMESPACE cleed:: FILE cleed-shared-targets.cmake
        DESTINATION "${_cmake}" COMPONENT development)
elseif(WIN32)
    set(CLEED_CORE_PC_LIBRARY cleed_coreStatic)
endif()
if(CLEED_CORE_STATIC)
    install(TARGETS cleed_coreStatic EXPORT cleed-static
        ARCHIVE DESTINATION "${CLEED_CORE_LIBDIR}" COMPONENT development)
    install(EXPORT cleed-static NAMESPACE cleed:: FILE cleed-static-targets.cmake
        DESTINATION "${_cmake}" COMPONENT development)
endif()

include(CMakePackageConfigHelpers)
configure_package_config_file(cleed-config.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/cleed-config.cmake"
    INSTALL_DESTINATION "${_cmake}" NO_SET_AND_CHECK_MACRO)
set(_version_file "${CMAKE_CURRENT_BINARY_DIR}/cleed-config-version.cmake")
write_basic_package_version_file("${_version_file}" VERSION "${CLEED_VERSION}" COMPATIBILITY SameMajorVersion)
if(NOT CLEED_VERSION STREQUAL PROJECT_VERSION)  # CMake does not read the text behind the numbers
    file(READ "${_version_file}" _text)
    file(WRITE "${_version_file}" "# ${CLEED_VERSION} is older than ${PROJECT_VERSION}
if(PACKAGE_FIND_VERSION VERSION_EQUAL \"${PROJECT_VERSION}\")
    set(PACKAGE_VERSION \"${CLEED_VERSION}\")
    set(PACKAGE_VERSION_COMPATIBLE FALSE)
    return()
endif()

${_text}")
endif()
string(REPLACE "-" "~" CLEED_CORE_PC_VERSION "${CLEED_VERSION}")    # for pkg-config 1.0.0~rc.1 is older than 1.0.0
configure_file(cleed_core.pc.in "${CMAKE_CURRENT_BINARY_DIR}/cleed_core.pc" @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/cleed-config.cmake" "${_version_file}"
    DESTINATION "${_cmake}" COMPONENT development)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/cleed_core.pc"
    DESTINATION "${CLEED_CORE_LIBDIR}/pkgconfig" COMPONENT development)
install(FILES "${PROJECT_SOURCE_DIR}/src/include/cleed_core.h" "${PROJECT_SOURCE_DIR}/src/include/cleed_core.hpp"
    DESTINATION include COMPONENT development)
