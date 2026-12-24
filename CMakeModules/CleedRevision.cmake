# Revision of the source code: short number of the git commit and its date, for example
# "0123456789ab 2026-12-27". The programs write it into their files (line "#rv" of the result
# files), see doc/corrections.rst. It never contains the date of the build or a folder, so that
# two builds of one commit are the same.
#
# The first of these which is known:
#   1. -DCLEED_REVISION="..." (for packages which are built without git),
#   2. the commit of the checkout, with "+changes" if source files were changed,
#   3. the file REVISION, which "git archive" and the archives of GitHub fill in,
#   4. "unknown".
#
# This file is used twice: by CMakeLists.txt, and as a script for each build, because the
# commit can change without a new configuration.

if(CMAKE_SCRIPT_MODE_FILE)
    # cmake -DSOURCE=<folder> -DOUTPUT=<header> [-DGIT=<program>] [-DREVISION=<text>] -P CleedRevision.cmake
    set(text "${REVISION}")

    if(NOT text AND GIT AND EXISTS "${SOURCE}/.git")
        # .git in SOURCE itself: an archive inside of the checkout of another project has none
        # These variables belong to another repository if a git hook starts the build
        foreach(name GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_COMMON_DIR GIT_OBJECT_DIRECTORY GIT_SHALLOW_FILE)
            unset(ENV{${name}})
        endforeach()
        set(ENV{GIT_OPTIONAL_LOCKS} 0)
        set(git "${GIT}" -C "${SOURCE}")
        execute_process(COMMAND ${git} log -1 --date=short "--format=%H %cd"
            RESULT_VARIABLE code OUTPUT_VARIABLE commit ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(code EQUAL 0 AND commit MATCHES "^([0-9a-f]+) ([0-9]+-[0-9]+-[0-9]+)$")
            string(SUBSTRING "${CMAKE_MATCH_1}" 0 12 number)
            set(date "${CMAKE_MATCH_2}")
            # Files which git does not know are not looked for: a new source file is only compiled if
            # a CMakeLists.txt names it, and this is a change.
            # The configuration writes these files of the repository:
            set(written)
            foreach(file caoi_leed caoi_rfac ftsmooth latt leed_ver leed_ver_sym patt patt_ver rfac_ver search_ver)
                list(APPEND written ":(exclude)src/include/${file}.h")
            endforeach()
            list(APPEND written ":(exclude)src/mkiv/mkiv_ver.h" ":(exclude,glob)src/**/*.rc"
                ":(exclude,glob)src/*-gui/**")
            execute_process(COMMAND ${git} diff --quiet HEAD -- src CMakeLists.txt CMakeModules VERSION ${written}
                RESULT_VARIABLE code OUTPUT_QUIET ERROR_QUIET)
            if(NOT code EQUAL 0)
                string(APPEND number "+changes")
            endif()
            set(text "${number} ${date}")
        endif()
    endif()

    if(NOT text AND EXISTS "${SOURCE}/REVISION")
        file(STRINGS "${SOURCE}/REVISION" line LIMIT_COUNT 1)
        if(line MATCHES "^([0-9a-f]+) ([0-9]+-[0-9]+-[0-9]+)$")
            string(SUBSTRING "${CMAKE_MATCH_1}" 0 12 number)
            set(text "${number} ${CMAKE_MATCH_2}")
        endif()
    endif()

    # one short line without quotation marks and folders
    string(REGEX REPLACE "[^-0-9A-Za-z.+_ ]" "" text "${text}")
    string(STRIP "${text}" text)
    string(LENGTH "${text}" length)
    if(length GREATER 60)
        string(SUBSTRING "${text}" 0 60 text)
    endif()
    if(text STREQUAL "")
        set(text "unknown")
    endif()

    set(header "/* written by CMakeModules/CleedRevision.cmake */\n#define CLEED_REVISION \"${text}\"\n")
    set(old "")
    if(EXISTS "${OUTPUT}")
        file(READ "${OUTPUT}" old)
    endif()
    if(NOT old STREQUAL header) # the same text: nothing to compile again
        file(WRITE "${OUTPUT}" "${header}")
    endif()
    return()
endif()

set(CLEED_REVISION "" CACHE STRING "Revision for the result files if the source is not a git checkout")
find_program(CLEED_GIT git)
mark_as_advanced(CLEED_GIT)

set(CLEED_REVISION_DIR "${PROJECT_BINARY_DIR}/generated")
set(CLEED_REVISION_HEADER "${CLEED_REVISION_DIR}/cleed_revision_value.h")
set(_git "")
if(CLEED_GIT)
    set(_git "${CLEED_GIT}")
endif()
set(_command "${CMAKE_COMMAND}" "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DOUTPUT=${CLEED_REVISION_HEADER}"
    "-DGIT=${_git}" "-DREVISION=${CLEED_REVISION}" -P "${CMAKE_CURRENT_LIST_FILE}")
execute_process(COMMAND ${_command})
add_custom_target(cleed_revision COMMAND ${_command} BYPRODUCTS "${CLEED_REVISION_HEADER}" VERBATIM)

# cleed_use_revision(<target>...): the target can include cleed_revision.h with the value of this build
function(cleed_use_revision)
    foreach(target ${ARGN})
        add_dependencies(${target} cleed_revision)
        target_include_directories(${target} PRIVATE "${CLEED_REVISION_DIR}")
        target_compile_definitions(${target} PRIVATE CLEED_HAVE_REVISION)
    endforeach()
endfunction()
