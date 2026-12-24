# The R factor as a library (src/include/cleed_core.h). It contains the functions of crfac which do not read files.
set(core_SRCS cleed_curve.c cleed_rfactor.c)
foreach(_file crflorentz crfmklide crfmklist crfr1 crfr2 crfrb crfrmin crfrp crfrs crfsort crfspline crfsplint)
    list(APPEND core_SRCS "${PROJECT_SOURCE_DIR}/src/rfac/${_file}.c")
endforeach()

set(_targets cleed_coreStatic)
if(NOT EMSCRIPTEN)  # no shared libraries there
    list(APPEND _targets cleed_core)
    add_library(cleed_core SHARED ${core_SRCS})
endif()
add_library(cleed_coreStatic STATIC ${core_SRCS})
if(NOT WIN32)
    set_target_properties(cleed_coreStatic PROPERTIES OUTPUT_NAME cleed_core)
endif()

foreach(_target ${_targets})
    target_compile_definitions(${_target} PRIVATE CLEED_CORE_BUILD CLEED_CORE_VERSION="${PROJECT_VERSION}")
    target_include_directories(${_target} PUBLIC
        "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/include>" "$<INSTALL_INTERFACE:include>")
    set_target_properties(${_target} PROPERTIES C_VISIBILITY_PRESET hidden)
    target_link_libraries(${_target} PRIVATE m)
endforeach()

if(TARGET cleed_core)
    if(WIN32)
        install(TARGETS cleed_core RUNTIME DESTINATION bin COMPONENT runtime ARCHIVE DESTINATION lib COMPONENT libraries)
    else()
        install(TARGETS cleed_core LIBRARY DESTINATION lib COMPONENT runtime)
    endif()
endif()
install(TARGETS cleed_coreStatic ARCHIVE DESTINATION lib COMPONENT libraries)
install(FILES "${PROJECT_SOURCE_DIR}/src/include/cleed_core.h" "${PROJECT_SOURCE_DIR}/src/include/cleed_core.hpp"
    DESTINATION include COMPONENT libraries)
