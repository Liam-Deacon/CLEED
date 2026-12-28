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
SET(CLEED_NSYM_VERSION_MAJOR "${CPACK_PACKAGE_VERSION_MAJOR}")
SET(CLEED_NSYM_VERSION_MINOR "${CPACK_PACKAGE_VERSION_MINOR}")
SET(CLEED_NSYM_VERSION_PATCH "${CPACK_PACKAGE_VERSION_PATCH}")
SET(CLEED_NSYM_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
CONFIGURE_FILE(  "${PROJECT_SOURCE_DIR}/src/include/leed_ver.h.in"
    "${PROJECT_SOURCE_DIR}/src/include/leed_ver.h" IMMEDIATE @ONLY )

###############################################################################
# Sources
###############################################################################
SET (cleed_nsym_SOURCE_DIR ${PROJECT_SOURCE_DIR}/src/leed_nsym CACHE STRING "" FORCE)
SET (cleed_sym_SOURCE_DIR ${PROJECT_SOURCE_DIR}/src/leed_sym CACHE STRING "" FORCE)

# basic qm functions
SET (QMOBJ 
    ${cleed_nsym_SOURCE_DIR}/qmbessm.c
    ${cleed_nsym_SOURCE_DIR}/qmcgc.c
    ${cleed_nsym_SOURCE_DIR}/qmhank.c
    ${cleed_nsym_SOURCE_DIR}/qmylm.c
)

# matrix library
SET (MATOBJ 
    ${cleed_nsym_SOURCE_DIR}/matabs.c
    ${cleed_nsym_SOURCE_DIR}/matalloc.c
    ${cleed_nsym_SOURCE_DIR}/matarralloc.c
    ${cleed_nsym_SOURCE_DIR}/matarrfree.c
    ${cleed_nsym_SOURCE_DIR}/matcgau.c
    ${cleed_nsym_SOURCE_DIR}/matcheck.c
    ${cleed_nsym_SOURCE_DIR}/matlu.c
    ${cleed_nsym_SOURCE_DIR}/matcol.c
    ${cleed_nsym_SOURCE_DIR}/matconj.c
    ${cleed_nsym_SOURCE_DIR}/matcop.c
    ${cleed_nsym_SOURCE_DIR}/matdiff.c
    ${cleed_nsym_SOURCE_DIR}/matext.c
    ${cleed_nsym_SOURCE_DIR}/matfree.c
    ${cleed_nsym_SOURCE_DIR}/matins.c
    ${cleed_nsym_SOURCE_DIR}/matinv.c
    ${cleed_nsym_SOURCE_DIR}/matrows.c
    ${cleed_nsym_SOURCE_DIR}/matmul.c
    ${cleed_nsym_SOURCE_DIR}/matnattovht.c
    ${cleed_nsym_SOURCE_DIR}/matread.c
    ${cleed_nsym_SOURCE_DIR}/matrow.c
    ${cleed_nsym_SOURCE_DIR}/matrm.c
    ${cleed_nsym_SOURCE_DIR}/matscal.c
    ${cleed_nsym_SOURCE_DIR}/matshow.c
    ${cleed_nsym_SOURCE_DIR}/matshowabs.c
    ${cleed_nsym_SOURCE_DIR}/matshowpar.c
    ${cleed_nsym_SOURCE_DIR}/matsqmod.c
    ${cleed_nsym_SOURCE_DIR}/mattrace.c
    ${cleed_nsym_SOURCE_DIR}/mattrans.c
    ${cleed_nsym_SOURCE_DIR}/matwrite.c
)

# input for LEED programs
SET (DEBOBJ ${cleed_nsym_SOURCE_DIR}/linpdebtemp.c)

SET (INPOBJ 
    ${cleed_nsym_SOURCE_DIR}/linpbullayer.c 
    ${cleed_nsym_SOURCE_DIR}/linpovllayer.c 
    ${cleed_nsym_SOURCE_DIR}/linpphasend.c  
    ${cleed_nsym_SOURCE_DIR}/linprdbulnd.c  
    ${cleed_nsym_SOURCE_DIR}/linprdpar.c    
    ${cleed_nsym_SOURCE_DIR}/linprdovlnd.c  
    ${cleed_nsym_SOURCE_DIR}/linpshowbop.c  
    ${cleed_nsym_SOURCE_DIR}/linpmatlm.c 
    # include lindebtemp.c
    ${DEBOBJ}
)

SET (INPOBJSYM
    ${cleed_sym_SOURCE_DIR}/linpbullaysym.c 
    ${cleed_sym_SOURCE_DIR}/linpovlaysym.c  
    ${cleed_sym_SOURCE_DIR}/linprdbulsym.c  
    ${cleed_sym_SOURCE_DIR}/linprdovlsym.c  
    ${cleed_sym_SOURCE_DIR}/linpphase.c     
    ${cleed_sym_SOURCE_DIR}/lbulkmat.c
    ${cleed_sym_SOURCE_DIR}/lsymcheck.c
)

# output for LEED programs
SET (OUTOBJ 
    ${cleed_nsym_SOURCE_DIR}/loutbmlist.c 
    ${cleed_nsym_SOURCE_DIR}/louthead.c   
    ${cleed_nsym_SOURCE_DIR}/loutint.c 
)
          
SET (OUTOBJSYM
    ${cleed_sym_SOURCE_DIR}/louthead2.c
    ${cleed_sym_SOURCE_DIR}/loutintsym.c
)

# beams:
SET (BEAMOBJ 
    ${cleed_nsym_SOURCE_DIR}/lbmgen.c    
    ${cleed_nsym_SOURCE_DIR}/lbmselect.c 
    ${cleed_nsym_SOURCE_DIR}/lbmset.c
)

SET (BEAMOBJSYM 
    ${cleed_sym_SOURCE_DIR}/lbmgensym.c 
    ${cleed_sym_SOURCE_DIR}/lbmrotmat.c
)
             
# parameter control:
SET (PCOBJ 
    ${cleed_nsym_SOURCE_DIR}/lpcmktlnd.c 
    ${cleed_nsym_SOURCE_DIR}/lpctemtl.c 
    ${cleed_nsym_SOURCE_DIR}/lpcupdatend.c
)

SET (PCOBJSYM 
    ${cleed_sym_SOURCE_DIR}/lsymcheck.c
    ${cleed_sym_SOURCE_DIR}/lpcupdate.c
    ${cleed_sym_SOURCE_DIR}/lpcmktl.c
)

# layer doubling:
SET (LDOBJ 
    ${cleed_nsym_SOURCE_DIR}/lld2n.c      
    ${cleed_nsym_SOURCE_DIR}/lld2lay.c    
    ${cleed_nsym_SOURCE_DIR}/lld2layrpm.c 
    ${cleed_nsym_SOURCE_DIR}/lldpotstep.c 
    ${cleed_nsym_SOURCE_DIR}/lldpotstep0.c
)

# multiple scattering:
SET (MSOBJ 
    ${cleed_nsym_SOURCE_DIR}/lmsbravlnd.c  
    ${cleed_nsym_SOURCE_DIR}/lmscomplnd.c  
    ${cleed_nsym_SOURCE_DIR}/lmslsumii.c   
    ${cleed_nsym_SOURCE_DIR}/lmslsumij.c   
    ${cleed_nsym_SOURCE_DIR}/lmspartinv.c  
    ${cleed_nsym_SOURCE_DIR}/lmstmatii.c   
    ${cleed_nsym_SOURCE_DIR}/lmstmatndii.c 
    ${cleed_nsym_SOURCE_DIR}/lmstmatij.c   
    ${cleed_nsym_SOURCE_DIR}/lmsymat.c     
    ${cleed_nsym_SOURCE_DIR}/lmsymatset.c  
    ${cleed_nsym_SOURCE_DIR}/lmsymmat.c    
    ${cleed_nsym_SOURCE_DIR}/lmsypy.c
)

SET (MSOBJSYM  
    ${cleed_sym_SOURCE_DIR}/lmscomplsym.c 
    ${cleed_sym_SOURCE_DIR}/lmscompksum.c 
    ${cleed_sym_SOURCE_DIR}/lmsbravlsym.c 
    ${cleed_sym_SOURCE_DIR}/lmsbravl.c    
    ${cleed_sym_SOURCE_DIR}/lmscompl.c    
    ${cleed_sym_SOURCE_DIR}/lmsltok.c
)

SET (CPLOBJ ${cleed_nsym_SOURCE_DIR}/cribasfun.c)

SET (PRGOBJ 
    ${cleed_nsym_SOURCE_DIR}/prgcheck.c 
    ${cleed_nsym_SOURCE_DIR}/lenergies.c
    ${cleed_nsym_SOURCE_DIR}/lhelp.c
    ${cleed_nsym_SOURCE_DIR}/cleed_mode.c
)

IF (WIN32)
    LIST (APPEND PRGOBJ 
        ${cleed_nsym_SOURCE_DIR}/getrusage_win32.c 
    )
ENDIF (WIN32)
         
SET (PRGOBJSYM
    ${cleed_sym_SOURCE_DIR}/lhelpsym.c
)

SET (TMAOBJ 
    ${cleed_nsym_SOURCE_DIR}/lpccumtl.c 
    ${cleed_nsym_SOURCE_DIR}/lpcmkms.c
)

SET (LEEDOBJ 
    ${CPLOBJ}  
    ${QMOBJ}   
    ${MATOBJ}  
    ${INPOBJ}  
    ${PCOBJ}   
    ${PRGOBJ}  
    ${OUTOBJ}  
    ${BEAMOBJ} 
    ${LDOBJ}   
    ${MSOBJ}   
    ${TMAOBJ}
)

SET (SYMOBJ 
    ${MSOBJSYM} 
    ${OUTOBJSYM} 
    ${INPOBJSYM} 
    ${PCOBJSYM}
    ${PRGOBJSYM}
    ${BEAMOBJSYM}
)

# Specify list of sources for each target

SET (leedlib_SRCS
    ${LEEDOBJ}
    ${SYMOBJ}
)

SET (cleed_nsym_SRCS cleed_nsym.c)
SET (cleed_SRCS
    ${cleed_nsym_SOURCE_DIR}/cleed.c
    ${cleed_nsym_SOURCE_DIR}/cleed_nsym.c
    ${cleed_sym_SOURCE_DIR}/cleed_sym.c
)

###############################################################################
# INSTALL TARGETS
###############################################################################
ADD_LIBRARY(leed ${leedlib_SRCS})
ADD_LIBRARY(leedStatic STATIC ${leedlib_SRCS})
CLEED_USE_REVISION(leed leedStatic)
FIND_PACKAGE(Threads REQUIRED)
TARGET_LINK_LIBRARIES(leed Threads::Threads)
TARGET_LINK_LIBRARIES(leedStatic Threads::Threads)
IF (USE_OPENMP)
    TARGET_LINK_LIBRARIES(leed OpenMP::OpenMP_C)
    TARGET_LINK_LIBRARIES(leedStatic OpenMP::OpenMP_C)
ENDIF ()
IF (WITH_BLAS)
    FOREACH (target leed leedStatic)
        TARGET_SOURCES(${target} PRIVATE ${cleed_nsym_SOURCE_DIR}/matblas.c)
        TARGET_COMPILE_DEFINITIONS(${target} PRIVATE USE_BLAS)
        TARGET_LINK_LIBRARIES(${target} ${BLAS_LIBRARIES} ${CMAKE_DL_LIBS})
    ENDFOREACH ()
ENDIF ()

IF (BUILD_SHARED_LIBS AND NOT WIN32 AND NOT EMSCRIPTEN) # otherwise both libraries are static, or have a file *.lib
    SET_TARGET_PROPERTIES(leedStatic PROPERTIES OUTPUT_NAME leed)
ENDIF()

IF (WIN32)
    ENABLE_LANGUAGE(RC)
    
    # configure for windows icon
    CONFIGURE_FILE ("${cleed_nsym_SOURCE_DIR}/res/windows/cleed_nsym.rc.in"
        "${cleed_nsym_SOURCE_DIR}/res/windows/cleed_nsym.rc" IMMEDIATE @ONLY ) 
        
    SET (cleed_nsym_SRCS ${cleed_nsym_SRCS} res/windows/cleed_nsym.rc)
    
    ADD_EXECUTABLE(cleed_nsym ${cleed_nsym_SRCS})
    ADD_EXECUTABLE(cleed ${cleed_SRCS})

    TARGET_LINK_LIBRARIES(leed ws2_32 psapi m)
    TARGET_LINK_LIBRARIES(leedStatic ws2_32 psapi m)
    TARGET_LINK_LIBRARIES(cleed_nsym ws2_32 psapi)
    TARGET_LINK_LIBRARIES(cleed ws2_32 psapi)
    
ELSE (WIN32)
    
    IF (UNIX)
    
        IF(APPLE)
        
            ADD_EXECUTABLE(cleed_nsym ${cleed_nsym_SRCS})
            ADD_EXECUTABLE(cleed ${cleed_SRCS})
            
            TARGET_LINK_LIBRARIES(leed m)
            TARGET_LINK_LIBRARIES(leedStatic m)
            
        ELSE(APPLE)
        
            ADD_EXECUTABLE(cleed_nsym ${cleed_nsym_SRCS})  
            ADD_EXECUTABLE(cleed ${cleed_SRCS})
            
            TARGET_LINK_LIBRARIES(leed m)
            TARGET_LINK_LIBRARIES(leedStatic m)
        ENDIF(APPLE)
        
    ENDIF(UNIX)
    
ENDIF (WIN32)

TARGET_COMPILE_DEFINITIONS(cleed PRIVATE CLEED_NO_MAIN)

IF (WIN32)
    TARGET_LINK_LIBRARIES (cleed_nsym leedStatic m)
    TARGET_LINK_LIBRARIES (cleed leedStatic m)
ELSE()
    TARGET_LINK_LIBRARIES (cleed_nsym leed m)
    TARGET_LINK_LIBRARIES (cleed leed m)
ENDIF()


IF (WIN32)
    INSTALL (TARGETS leed cleed_nsym cleed
        COMPONENT runtime
        RUNTIME DESTINATION bin 
        LIBRARY DESTINATION bin
        ARCHIVE DESTINATION lib COMPONENT libraries
    )
ELSE (WIN32)
    INSTALL (TARGETS leed cleed_nsym cleed
        COMPONENT runtime
        RUNTIME DESTINATION bin 
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib COMPONENT libraries
    )
ENDIF (WIN32)
    
INSTALL (TARGETS leedStatic COMPONENT libraries ARCHIVE DESTINATION lib)
