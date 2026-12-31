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

IF (BUILD_SET_ENV)
    FIND_PACKAGE(PythonInterp)     # the version in the name of the DLL of Python
    FIND_PACKAGE(PythonLibs)
ENDIF()
IF (PYTHONLIBS_FOUND AND BUILD_SET_ENV)

    INCLUDE_DIRECTORIES(${PYTHON_INCLUDE_DIRS} ${PYTHON_INCLUDE_DIR})
    ADD_EXECUTABLE(set_env set_env.c)
    TARGET_LINK_LIBRARIES(set_env ${PYTHON_LIBRARIES} ${PYTHON_LIBRARY})

    IF (WIN32)
        FIND_LIBRARY(LIBPYTHON python${PYTHON_VERSION_MAJOR}${PYTHON_VERSION_MINOR}.dll 
            PATHS "C:/Windows/System32" "C:/Windows/SysWOW64")
        INSTALL(FILES ${LIBPYTHON} DESTINATION bin COMPONENT runtime) 
    ENDIF(WIN32)
    
    INSTALL(TARGETS set_env RUNTIME DESTINATION bin COMPONENT runtime)
    
ENDIF (PYTHONLIBS_FOUND AND BUILD_SET_ENV)
    
# install scripts
IF (WIN32)
    INSTALL(FILES
        set_env.cmd set_env_aoi.bat set_env_csym.bat set_env_aoi_csym.bat set_env.py
        DESTINATION "${CLEED_DATA_DIR}/bin"
        COMPONENT applications
    )
ELSE (WIN32)
    # (not set_env2exe.py, which belongs to the build with Python 2)
    INSTALL(PROGRAMS
        set_env.sh set_env_aoi.sh set_env_csym.sh set_env_aoi_csym.sh set_env.py
        DESTINATION "${CLEED_DATA_DIR}/bin"
        COMPONENT applications
    )
    INSTALL(FILES set_env.csh DESTINATION "${CLEED_DATA_DIR}/bin" COMPONENT applications)
ENDIF (WIN32)
