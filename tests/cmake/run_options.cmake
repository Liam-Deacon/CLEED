# Configure the project several times in the same folder: 1 and TRUE mean the same as ON,
# 0 the same as OFF, and the folder of the installation stays the same.
#
# Variables: SOURCE (top folder), DIR (working folder), GENERATOR, MAKE, CC, CXX
cmake_minimum_required(VERSION 3.16)

set(options BUILD_SHARED_LIBS INSTALL_DOC PACK_SOURCE USE_OPENMP WITH_GSL WITH_QT)
file(REMOVE_RECURSE "${DIR}")
unset(ENV{CMAKE_INSTALL_PREFIX})       # a new default in CMake 3.29 and later
set(arguments -S "${SOURCE}" -B "${DIR}" -G "${GENERATOR}" "-DCMAKE_C_COMPILER=${CC}" "-DCMAKE_CXX_COMPILER=${CXX}"
    -DWITH_PHASESHIFTS=OFF -DBUILD_MKIV=OFF -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release)
if(MAKE)
    list(APPEND arguments "-DCMAKE_MAKE_PROGRAM=${MAKE}")
endif()

# everything which depends on the options: the variables and flags, the packages and the installed files
function(configure value result)
    set(values "")
    foreach(option IN LISTS options)
        list(APPEND values "-D${option}=${value}")
    endforeach()
    execute_process(COMMAND ${CMAKE_COMMAND} ${arguments} ${values}
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "options with the value ${value}: '${code}' ${out}${err}")
    endif()
    string(REGEX REPLACE "^.*(-- BUILD_SHARED_LIBS = .*)-- Change a value with.*$" "\\1" text "${out}")
    string(REGEX REPLACE " = (1|TRUE)\n" " = ON\n" text "${text}")
    string(REGEX REPLACE " = 0\n" " = OFF\n" text "${text}")
    foreach(file CPackConfig.cmake src/cmake_install.cmake src/leed_nsym/cmake_install.cmake cmake_install.cmake)
        file(READ "${DIR}/${file}" content)
        string(APPEND text "${file}:\n${content}\n")
    endforeach()
    set(${result} "${text}" PARENT_SCOPE)
endfunction()

function(expect_same value expected text)
    if(NOT text STREQUAL expected)
        file(WRITE "${DIR}/expected.txt" "${expected}")
        file(WRITE "${DIR}/${value}.txt" "${text}")
        message(FATAL_ERROR "${value} is not the same as ON or OFF, see ${DIR}/${value}.txt and expected.txt")
    endif()
endfunction()

configure(ON on)
foreach(value 1 TRUE)
    configure(${value} text)
    expect_same(${value} "${on}" "${text}")
endforeach()
configure(OFF off)
configure(0 text)
expect_same(0 "${off}" "${text}")

# ON and OFF must be different
foreach(pattern "CPACK_COMPONENTS_ALL [^\n]*documentation" "CPACK_COMPONENTS_ALL [^\n]*source"
        "leed_nsym/[^\n]*(leed[.]dll|libleed[.](so|dylib))")
    if(NOT on MATCHES "${pattern}")
        message(FATAL_ERROR "not found with ON: ${pattern}")
    endif()
    if(off MATCHES "${pattern}")
        message(FATAL_ERROR "found with OFF: ${pattern}")
    endif()
endforeach()
