# The atoms written by latt must form the bulk crystal for every surface.
# Variables: PROGRAM, NEIGHBOURS (programs)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/latt_crystal")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

# check(<distance> <number of nearest neighbours> <a> <lattice points per cube>
#       <options>...): a = 0 for lattices which are not fcc or bcc
function(check distance number a centres)
    # h, k, l and the number of layers
    foreach(surface "0 0 1 8" "1 1 0 12" "1 1 1 12" "2 1 0 16" "4 1 1 40" "7 7 2 80")
        separate_arguments(hkl UNIX_COMMAND "${surface}")
        list(GET hkl 0 h)
        list(GET hkl 1 k)
        list(GET hkl 2 l)
        list(GET hkl 3 layers)
        # fill the image with atoms, or with complete unit cells
        foreach(cells 0 10)
            file(REMOVE "${dir}/out.xyz")
            execute_process(
                COMMAND "${PROGRAM}" -h ${h} -k ${k} -l ${l} ${ARGN}
                        -d 16 --max-cells ${cells} --max-layers ${layers} -o out.xyz
                WORKING_DIRECTORY "${dir}"
                RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
            if(NOT code EQUAL 0)
                message(FATAL_ERROR "latt ${ARGN} (${surface}, --max-cells ${cells}) failed (${code}): ${err}")
            endif()
            set(cubic "")
            if(a)
                set(image 0)
                if(cells EQUAL 0)
                    set(image 30)
                endif()
                set(cubic ${a} ${centres} ${h} ${k} ${l} ${layers} ${image})
            endif()
            execute_process(
                COMMAND "${NEIGHBOURS}" out.xyz ${distance} ${number} ${cubic}
                WORKING_DIRECTORY "${dir}"
                RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
            if(NOT code EQUAL 0)
                message(FATAL_ERROR "latt ${ARGN} (${surface}, --max-cells ${cells}): ${out}${err}(expected ${number} at ${distance})")
            endif()
        endforeach()
    endforeach()
endfunction()

check(2.4890 12 3.52 4 -t fcc -a 3.52 -n Ni)
check(2.4855 8 2.87 2 -t bcc -a 2.87 -n Fe)
check(2.3513 4 0 0 -t dia -a 5.43 -n Si)
check(2.7000 12 0 0 -t hcp -a 2.70 -c 4.4091 -n Ru)
file(WRITE "${dir}/cscl.latt" "a1: 4.0 0.0 0.0\na2: 0.0 4.0 0.0\na3: 0.0 0.0 4.0\n"
     "pb: Cs 0.0 0.0 0.0\npb: Cl 2.0 2.0 2.0\n")
check(3.4641 8 0 0 --input cscl.latt)

# the second vector of this unit cell is longer than the default limit
execute_process(
    COMMAND "${PROGRAM}" -h 7 -k 7 -l 2 -t fcc -a 3.52 -n Ni -o none.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 1 OR NOT err MATCHES "no unit cell")
    message(FATAL_ERROR "incomplete unit cell is accepted (${code}): ${err}")
endif()

# an atom far below its unit cell: it comes from the unit cell above the surface
file(WRITE "${dir}/below.latt" "a1: 4 0 0\na2: 0 4 0\na3: 0 0 3\n"
     "pb: Cu 0 0 0\npb: Cu 2 2 -4\nnl: 3\nuc: 0\nil: 4\n")
execute_process(
    COMMAND "${PROGRAM}" --input below.latt -o below.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
file(STRINGS "${dir}/below.xyz" atoms REGEX "^Cu ")
string(REGEX REPLACE "[^;]* -?([0-9]+)\\.000" "\\1" atoms "${atoms}")
list(SORT atoms)
if(NOT code EQUAL 0 OR NOT atoms STREQUAL "0;1;3;4;6;7")
    message(FATAL_ERROR "atom below its unit cell (${code}): ${atoms}")
endif()

# a slab with an empty space, longer than ten times the shortest vector
file(WRITE "${dir}/slab.latt" "a1: 2.5 0 0\na2: 0 2.5 0\na3: 0 0 30\n"
     "pb: Cu 0 0 0\nnl: 2\nuc: 0\nil: 2.5\n")
execute_process(
    COMMAND "${PROGRAM}" --input slab.latt -o slab.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 0)
    message(FATAL_ERROR "slab (${code}): ${err}")
endif()
file(STRINGS "${dir}/slab.xyz" atoms REGEX "^Cu ")
if(NOT atoms MATCHES "^Cu[^;]*;Cu[^;]* -30\\.000$")
    message(FATAL_ERROR "slab: ${atoms}")
endif()

# 12 layers which are displaced against each other, one atom each
file(WRITE "${dir}/shifted.latt" "a1: 4 0 0\na2: 0 4 0\na3: 2 0 3\n"
     "pb: Cu 0 0 0\nnl: 12\nuc: 0\nil: 4\n")
execute_process(
    COMMAND "${PROGRAM}" --input shifted.latt -o shifted.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
file(STRINGS "${dir}/shifted.xyz" atoms REGEX "^Cu ")
set(expected "")
foreach(depth 0 3 6 9 12 15 18 21 24 27 30 33)
    list(LENGTH expected n)
    math(EXPR x "2 * (${n} % 2)")
    list(APPEND expected "${x} -${depth}")
endforeach()
string(REGEX REPLACE "Cu +-?([0-9]+)\\.000 +-?0\\.000 +-?([0-9]+)\\.000" "\\1 -\\2" atoms "${atoms}")
if(NOT code EQUAL 0 OR NOT atoms STREQUAL expected)
    message(FATAL_ERROR "displaced layers (${code}): ${atoms}")
endif()

execute_process(
    COMMAND "${PROGRAM}" -t fcc -a 3.52 -n Ni --max-atoms 5 -o few.xyz
    WORKING_DIRECTORY "${dir}"
    RESULT_VARIABLE code OUTPUT_QUIET ERROR_VARIABLE err)
if(NOT code EQUAL 1 OR NOT err MATCHES "maximum: 5")
    message(FATAL_ERROR "--max-atoms is not observed (${code}): ${err}")
endif()
