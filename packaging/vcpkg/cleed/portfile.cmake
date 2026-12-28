# Overlay port for vcpkg:   vcpkg install cleed --overlay-ports=packaging/vcpkg
# Builds the source folder which contains this file, without mkiv, which needs libtiff.
get_filename_component(source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
# a copy, because the configuration writes the version into header files of the source
set(SOURCE_PATH "${CURRENT_BUILDTREES_DIR}/src")
file(REMOVE_RECURSE "${SOURCE_PATH}")
foreach(name CMakeLists.txt CMakeModules cmake_uninstall.cmake.in VERSION REVISION Readme.md COPYING LICENSE.txt
        AUTHORS.txt src)
    if(EXISTS "${source}/${name}")
        file(COPY "${source}/${name}" DESTINATION "${SOURCE_PATH}")
    endif()
endforeach()
file(COPY "${source}/data/phase/ORIGINS.txt" DESTINATION "${SOURCE_PATH}/data/phase")

string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "dynamic" shared)
string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "static" static)
vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    DISABLE_PARALLEL_CONFIGURE          # debug and release write the same header files
    OPTIONS
        -DBUILD_SHARED_LIBS=OFF         # the programs contain their libraries
        -DCLEED_CORE_SHARED=${shared}
        -DCLEED_CORE_STATIC=${static}
        -DBUILD_MKIV=OFF
        -DBUILD_TESTING=OFF
        -DINSTALL_DOC=OFF
        -DUSE_OPENMP=OFF
        -DWITH_PHASESHIFTS=OFF
        -DWITH_QT=OFF
)
vcpkg_cmake_build()
foreach(type debug release)
    if(NOT DEFINED VCPKG_BUILD_TYPE OR VCPKG_BUILD_TYPE STREQUAL type)
        set(folder "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-rel")
        set(prefix "${CURRENT_PACKAGES_DIR}")
        set(config Release)
        if(type STREQUAL "debug")
            set(folder "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-dbg")
            set(prefix "${CURRENT_PACKAGES_DIR}/debug")
            set(config Debug)
        endif()
        foreach(component runtime development)
            vcpkg_execute_required_process(
                COMMAND "${CMAKE_COMMAND}" --install "${folder}" --config ${config} --prefix "${prefix}"
                    --component ${component}
                WORKING_DIRECTORY "${folder}"
                LOGNAME "install-${component}-${TARGET_TRIPLET}-${type}")
        endforeach()
    endif()
endforeach()
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/cleed)
vcpkg_fixup_pkgconfig()
vcpkg_copy_pdbs()

file(GLOB programs "${CURRENT_PACKAGES_DIR}/bin/*")
list(FILTER programs EXCLUDE REGEX "[.](dll|pdb)$")
list(TRANSFORM programs REPLACE "^.*/([^/]*)$" "\\1")
list(TRANSFORM programs REPLACE "[.]exe$" "")
vcpkg_copy_tools(TOOL_NAMES ${programs} AUTO_CLEAN)
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
if(static)
    file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/bin" "${CURRENT_PACKAGES_DIR}/debug/bin")
endif()
set(licences "${SOURCE_PATH}/LICENSE.txt" "${SOURCE_PATH}/COPYING")
if(VCPKG_TARGET_IS_WINDOWS)
    list(APPEND licences "${SOURCE_PATH}/src/leed_nsym/MPIR.txt")
endif()
vcpkg_install_copyright(FILE_LIST ${licences})
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
