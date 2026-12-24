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

# Program information
SET(PATT_VERSION_MAJOR "${CPACK_PACKAGE_VERSION_MAJOR}")
SET(PATT_VERSION_MINOR "${CPACK_PACKAGE_VERSION_MINOR}")
SET(PATT_VERSION_PATCH "${CPACK_PACKAGE_VERSION_PATCH}")
SET(PATT_MAINTAINER "${CPACK_PACKAGE_VENDOR} <${CPACK_PACKAGE_CONTACT}>")
CONFIGURE_FILE( "${PROJECT_SOURCE_DIR}/src/include/patt.h.in"
   "${PROJECT_SOURCE_DIR}/src/include/patt.h" IMMEDIATE @ONLY )

###############################################################################
# Sources
###############################################################################
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# everything apart from the main program, also for the tests
ADD_LIBRARY(patt_core OBJECT
    pattern.c
    spots.c
    patt_args.c
    patt_colors.c
    patt_decode_vectors.c
    patt_draw.c
    patt_draw_ps.c
    patt_draw_svg.c
    patt_help.c
    patt_text.c
)

SET (patt_SRCS patt.c $<TARGET_OBJECTS:patt_core>)

###############################################################################
# INSTALL TARGETS
###############################################################################
IF (WIN32)
    ENABLE_LANGUAGE(RC)
    # configure for windows icon
    CONFIGURE_FILE ("${CMAKE_CURRENT_SOURCE_DIR}/res/windows/patt.rc.in"
        "${CMAKE_CURRENT_SOURCE_DIR}/res/windows/patt.rc" IMMEDIATE @ONLY )

    SET (patt_SRCS ${patt_SRCS} res/windows/patt.rc)
ENDIF (WIN32)

ADD_EXECUTABLE(patt ${patt_SRCS})

TARGET_LINK_LIBRARIES (patt ${EXTRA_LIBS} m)

INSTALL (TARGETS patt
    RUNTIME DESTINATION bin
    COMPONENT runtime
)
