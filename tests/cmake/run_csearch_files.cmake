# csearch stops with the status 1 and the name of the file if it cannot read or write one of its files. It must not
# calculate the R factor of an old or an incomplete structure.
# Variables: PROGRAM, LEED, RFAC, STUB (folder with stub.inp, stub.bul, stub.ctr), LIMIT (is there "ulimit -f"?)
include("${CMAKE_CURRENT_LIST_DIR}/clean_environment.cmake")
set(dir "${CMAKE_CURRENT_BINARY_DIR}/csearch_files")
set(ENV{CSEARCH_LEED} "${LEED}")
set(ENV{CSEARCH_RFAC} "${RFAC}")

function(csearch expected)
    execute_process(COMMAND "${PROGRAM}" -i stub.inp --max-evals 3 WORKING_DIRECTORY "${dir}"
        RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(expected STREQUAL "")
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "csearch failed: ${code} ${err}")
        endif()
    elseif(NOT code EQUAL 1 OR NOT err MATCHES "${expected}")
        message(FATAL_ERROR "expected \"${expected}\": ${code} ${err}")
    endif()
endfunction()

macro(start)
    file(REMOVE_RECURSE "${dir}")
    file(COPY "${STUB}/" DESTINATION "${dir}")
endmacro()

start()
csearch("")

start()
file(REMOVE "${dir}/stub.bul")
csearch("open[^\n]*stub[.]bul")

# A wrong number stops csearch, in both files. The reader of the angles has no check of its own.
foreach(name stub.bul stub.inp)
    foreach(line "it: x" "ip: x")
        start()
        file(APPEND "${dir}/${name}" "\n${line}\n")
        csearch("a number is missing or not complete[^\n]*: ${line}")
    endforeach()
endforeach()

foreach(name stub.log stub.par stub.bsr)
    start()
    file(MAKE_DIRECTORY "${dir}/${name}")               # a file with this name cannot be written
    csearch("open[^\n]*${name}")
endforeach()

# A log file or a vertex file which is not complete is an error at the end of the search.
start()
file(MAKE_DIRECTORY "${dir}/stub.ver")
csearch("error[^\n]*stub[.]ver. is not complete[^\n]*\n$")
if(LIMIT)                                               # only the log file is longer than 1 kB, or 512 bytes in some shells
    foreach(method si po sa ps de sc)
        start()
        execute_process(COMMAND sh -c "trap '' XFSZ; ulimit -f 1; \"$0\" -i stub.inp -s ${method} --max-evals 4" "${PROGRAM}"
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        if(NOT code EQUAL 1 OR NOT err MATCHES "error[^\n]*stub[.]log. is not complete[^\n]*\n$" OR NOT EXISTS "${dir}/stub.pmin")
            message(FATAL_ERROR "-s ${method}, full disk: ${code} ${err}")
        endif()
    endforeach()
endif()

if(EXISTS "/dev/full")                                  # Linux: each write fails, as on a full disk
    foreach(name stub.par stub.bsr)
        start()
        file(CREATE_LINK "/dev/full" "${dir}/${name}" SYMBOLIC)
        csearch("could not write[^\n]*${name}")
    endforeach()
endif()
