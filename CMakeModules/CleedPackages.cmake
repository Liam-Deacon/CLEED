# The files and the settings of the packages for a release: archives, .deb, .rpm and the installer for Windows.
#
#   cmake -S . -B build -DBUILD_SHARED_LIBS=OFF -DCLEED_CORE_SHARED=ON -DUSE_OPENMP=OFF ...
#   cmake --build build && cd build && cpack -G TGZ
#
# For .deb and .rpm the files go into /usr. Configure again before cpack, nothing is compiled again:
#   cmake build -DCLEED_DATA_DIR=share/cleed [-DCLEED_CORE_LIBDIR=lib64]
# .github/workflows/packages.yaml makes and tests all of them.

# Components of a package. "cmake --install" also installs the others: all header files, static libraries, examples and
# phase shifts. The packages only have phase shifts of known origin, as the package for Python.
SET(CPACK_COMPONENTS_ALL runtime development package)
IF (NOT EMSCRIPTEN)
    LIST(APPEND CPACK_COMPONENTS_ALL applications)
ENDIF ()
IF (WITH_QT)
    LIST(APPEND CPACK_COMPONENTS_ALL gui)
ENDIF ()
IF (INSTALL_DOC)
    LIST(APPEND CPACK_COMPONENTS_ALL documentation)
ENDIF ()
IF (PACK_SOURCE)
    LIST(APPEND CPACK_COMPONENTS_ALL source)
ENDIF ()
SET(CPACK_COMPONENT_RUNTIME_DISPLAY_NAME "Programs")
SET(CPACK_COMPONENT_RUNTIME_REQUIRED ON)
SET(CPACK_COMPONENT_APPLICATIONS_DISPLAY_NAME "Scripts for the environment")
SET(CPACK_COMPONENT_DEVELOPMENT_DISPLAY_NAME "Library for C and C++")
SET(CPACK_COMPONENT_PACKAGE_DISPLAY_NAME "Examples, phase shifts and licences")
SET(CPACK_COMPONENT_PACKAGE_REQUIRED ON)
SET(CPACK_COMPONENT_GUI_DISPLAY_NAME "GUI (experimental)")
# all components in one file
SET(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
SET(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
SET(CPACK_DEB_COMPONENT_INSTALL ON)
SET(CPACK_RPM_COMPONENT_INSTALL ON)
SET(CPACK_PROJECT_CONFIG_FILE "${PROJECT_SOURCE_DIR}/CMakeModules/CleedCPackOptions.cmake")

# the libraries of Visual Studio, not in "runtime", because Python has them already
SET(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT package)
INCLUDE(InstallRequiredSystemLibraries)

# not in share/doc: Fedora and Debian can leave this folder out
SET(_licenses "${CLEED_DATA_DIR}/licenses")
INSTALL(FILES LICENSE.txt AUTHORS.txt DESTINATION "${_licenses}" COMPONENT package)
INSTALL(FILES COPYING DESTINATION "${_licenses}" RENAME GPL-3.txt COMPONENT package)
IF (WIN32)                                  # getrusage_win32.c, under the GNU Lesser General Public License
    INSTALL(FILES src/leed_nsym/MPIR.txt DESTINATION "${_licenses}" COMPONENT package)
ENDIF ()
IF (BUILD_MKIV AND VCPKG_INSTALLED_DIR)     # libtiff and its libraries are in the program mkiv
    FILE(GLOB _files "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/*/copyright")
    SET(_sources "The program mkiv contains these libraries. Their licences are in the other files of this folder.\n\n")
    FOREACH (_file ${_files})
        GET_FILENAME_COMPONENT(_name "${_file}" DIRECTORY)
        GET_FILENAME_COMPONENT(_name "${_name}" NAME)
        IF (NOT _name MATCHES "^vcpkg-")    # tools for the build
            INSTALL(FILES "${_file}" DESTINATION "${_licenses}" RENAME "${_name}.txt" COMPONENT package)
            # vcpkg writes the address of the source, with its version, into a file for each library
            FILE(STRINGS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/${_name}/vcpkg.spdx.json" _lines
                REGEX "\"downloadLocation\": \"[a-z+]+://")
            FOREACH (_line ${_lines})
                STRING(REGEX REPLACE "^.*\"downloadLocation\": \"([^\"]*)\".*$" "\\1" _line "${_line}")
                STRING(APPEND _sources "${_name}: ${_line}\n")
            ENDFOREACH ()
        ENDIF ()
    ENDFOREACH ()
    FILE(WRITE "${PROJECT_BINARY_DIR}/SOURCES.txt" "${_sources}")
    INSTALL(FILES "${PROJECT_BINARY_DIR}/SOURCES.txt" DESTINATION "${_licenses}" COMPONENT package)
ENDIF ()
IF (EMSCRIPTEN)                             # its C library is in the programs
    INSTALL(FILES "${EMSCRIPTEN_ROOT_PATH}/LICENSE" DESTINATION "${_licenses}" RENAME emscripten.txt COMPONENT package)
    INSTALL(FILES "${EMSCRIPTEN_ROOT_PATH}/system/lib/libc/musl/COPYRIGHT" DESTINATION "${_licenses}" RENAME musl.txt
        COMPONENT package)
ENDIF ()

FILE(STRINGS data/phase/ORIGINS.txt _lines REGEX "^[^ ]+\\.phs +\\|")
FOREACH (_line ORIGINS.txt ${_lines})
    STRING(REGEX REPLACE " .*" "" _name "${_line}")
    INSTALL(FILES "data/phase/${_name}" DESTINATION "${CLEED_DATA_DIR}/phase" COMPONENT package)
    IF (SKBUILD)
        INSTALL(FILES "data/phase/${_name}" DESTINATION phase COMPONENT python)
    ENDIF ()
ENDFOREACH ()
INSTALL(DIRECTORY examples/library examples/latt examples/patt DESTINATION "${CLEED_DATA_DIR}/examples"
    COMPONENT package OPTIONAL)
INSTALL(DIRECTORY examples/models/nicu DESTINATION "${CLEED_DATA_DIR}/examples/models" COMPONENT package OPTIONAL)
IF (EMSCRIPTEN AND WASM_FOR_WEB)            # next to the programs, as doc/webassembly.rst says
    INSTALL(FILES examples/webassembly/calculate.js examples/webassembly/pool.js examples/webassembly/worker.js
        DESTINATION bin COMPONENT package)
ENDIF ()

SET(CPACK_PACKAGE_VERSION "${CLEED_VERSION}")
SET(CPACK_PACKAGE_HOMEPAGE_URL "https://liam-deacon.github.io/CLEED/")
CONFIGURE_FILE(COPYING "${PROJECT_BINARY_DIR}/COPYING.txt" COPYONLY)     # NSIS wants this ending
SET(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_BINARY_DIR}/COPYING.txt")
SET(CPACK_RESOURCE_FILE_README "${PROJECT_SOURCE_DIR}/Readme.md")
SET(CPACK_PACKAGE_INSTALL_DIRECTORY CLEED)

IF (EMSCRIPTEN)
    SET(_system webassembly)
ELSE ()
    STRING(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _processor)
    IF (CMAKE_OSX_ARCHITECTURES)
        STRING(REPLACE ";" "-" _processor "${CMAKE_OSX_ARCHITECTURES}")
    ENDIF ()
    STRING(REPLACE amd64 x86_64 _processor "${_processor}")
    STRING(TOLOWER "${CMAKE_SYSTEM_NAME}" _system)
    STRING(REPLACE darwin macos _system "${_system}")
    SET(_system "${_system}-${_processor}")
ENDIF ()
SET(CPACK_PACKAGE_FILE_NAME "cleed-${CLEED_VERSION}-${_system}")

SET(CPACK_GENERATOR TGZ)
STRING(REPLACE "-" "~" _version "${CLEED_VERSION}")    # 1.0.0~rc.1 is older than 1.0.0
SET(CPACK_DEBIAN_PACKAGE_VERSION "${_version}")
# (a Debian package needs the name and the address of a person here)
SET(CPACK_DEBIAN_PACKAGE_MAINTAINER "Liam Deacon <Liam-Deacon@users.noreply.github.com>")
SET(CPACK_DEBIAN_PACKAGE_SECTION science)
SET(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
SET(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
SET(CPACK_RPM_PACKAGE_VERSION "${_version}")
SET(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
SET(CPACK_RPM_FILE_NAME RPM-DEFAULT)
SET(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/lib64 /usr/lib64/cmake /usr/lib64/pkgconfig /usr/lib /usr/lib/cmake /usr/lib/pkgconfig)
IF (WIN32)
    SET(CPACK_GENERATOR "ZIP;NSIS")
    SET(CPACK_NSIS_DISPLAY_NAME "CLEED ${CLEED_VERSION}")
    SET(CPACK_VERBATIM_VARIABLES ON)
    STRING(REPLACE "/" "\\" _icon "${PROJECT_SOURCE_DIR}/src/res/CLEED.ico")   # NSIS does not accept "/" for an icon
    SET(CPACK_NSIS_MUI_ICON "${_icon}")
    SET(CPACK_NSIS_MUI_UNIICON "${_icon}")
    SET(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\cleed_nsym.exe")
    SET(CPACK_NSIS_HELP_LINK "https://liam-deacon.github.io/CLEED/")
    SET(CPACK_NSIS_URL_INFO_ABOUT "https://liam-deacon.github.io/CLEED/")
    SET(CPACK_NSIS_CONTACT "${CPACK_PACKAGE_CONTACT}")
    SET(CPACK_NSIS_MODIFY_PATH ON)
    SET(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
ENDIF ()
INCLUDE(CPack)
