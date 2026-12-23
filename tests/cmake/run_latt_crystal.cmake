# The atoms written by latt must form the bulk crystal for every surface.
# Variables: PROGRAM, NEIGHBOURS (programs)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/latt_crystal")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

# check(<distance> <number of nearest neighbours> <options>...)
function(check distance number)
    foreach(surface "0 0 1" "1 1 0" "1 1 1" "2 1 0")
        separate_arguments(hkl UNIX_COMMAND "${surface}")
        list(GET hkl 0 h)
        list(GET hkl 1 k)
        list(GET hkl 2 l)
        file(REMOVE "${dir}/out.xyz")
        execute_process(
            COMMAND "${PROGRAM}" -h ${h} -k ${k} -l ${l} ${ARGN}
                    --max-cells 10 --max-layers 12 -o out.xyz
            WORKING_DIRECTORY "${dir}"
            RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "latt ${ARGN} (${surface}) failed (${code}): ${err}")
        endif()
        execute_process(
            COMMAND "${NEIGHBOURS}" out.xyz ${distance} ${number}
            WORKING_DIRECTORY "${dir}"
            RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
        if(NOT code EQUAL 0)
            message(FATAL_ERROR "latt ${ARGN} (${surface}): ${out}${err}(expected ${number} at ${distance})")
        endif()
    endforeach()
endfunction()

check(2.4890 12 -t fcc -a 3.52 -n Ni)
check(2.4855 8 -t bcc -a 2.87 -n Fe)
check(2.3513 4 -t dia -a 5.43 -n Si)
check(2.7000 12 -t hcp -a 2.70 -c 4.4091 -n Ru)
file(WRITE "${dir}/cscl.latt" "a1: 4.0 0.0 0.0\na2: 0.0 4.0 0.0\na3: 0.0 0.0 4.0\n"
     "pb: Cs 0.0 0.0 0.0\npb: Cl 2.0 2.0 2.0\n")
check(3.4641 8 --input cscl.latt)

execute_process(
    COMMAND "${PROGRAM}" -t fcc -a 3.52 -n Ni --max-atoms 5 -o few.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 1 OR NOT err MATCHES "maximum: 5")
    message(FATAL_ERROR "--max-atoms is not observed (${code}): ${err}")
endif()
