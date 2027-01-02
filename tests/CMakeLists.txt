cmake_minimum_required(VERSION 3.16)

set(CLEED_TEST_INCLUDE_DIRS
    "${PROJECT_SOURCE_DIR}/src/include"
)

add_library(cleed_test_support OBJECT
    test_support.c
)
target_include_directories(cleed_test_support PRIVATE ${CLEED_TEST_INCLUDE_DIRS})

add_executable(test_cleed_mode
    test_cleed_mode.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_cleed_mode PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_cleed_mode PRIVATE leedStatic m)
else()
    target_link_libraries(test_cleed_mode PRIVATE leed m)
endif()
add_test(NAME cleed.mode COMMAND test_cleed_mode)

add_executable(test_lattice_read
    test_lattice_read.c
    $<TARGET_OBJECTS:latt_core>
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_lattice_read PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_lattice_read PRIVATE m)
add_test(NAME latt.read COMMAND test_lattice_read)

add_executable(test_lattice_read_edge_cases
    test_lattice_read_edge_cases.c
    $<TARGET_OBJECTS:latt_core>
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_lattice_read_edge_cases PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_lattice_read_edge_cases PRIVATE m)
add_test(NAME latt.read_edge_cases COMMAND test_lattice_read_edge_cases)

add_executable(test_lattice_setup
    test_lattice_setup.c
    $<TARGET_OBJECTS:latt_core>
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_lattice_setup PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_lattice_setup PRIVATE m)
add_test(NAME latt.setup COMMAND test_lattice_setup)

add_executable(test_search_amoeba
    test_search_amoeba.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_amoeba PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_amoeba PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_amoeba PRIVATE search m)
endif()
add_test(NAME search.amoeba COMMAND test_search_amoeba)

add_executable(test_search_powell
    test_search_powell.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_powell PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_powell PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_powell PRIVATE search m)
endif()
add_test(NAME search.powell COMMAND test_search_powell)

add_executable(test_search_annealing
    test_search_annealing.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_annealing PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_annealing PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_annealing PRIVATE search m)
endif()
add_test(NAME search.annealing COMMAND test_search_annealing)
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang") # -ffast-math removes the checks for nan and infinity
    target_compile_options(test_search_powell PRIVATE -fno-finite-math-only)
    target_compile_options(test_search_annealing PRIVATE -fno-finite-math-only)
endif()

# makes the second table of doc/algorithms/simulated_annealing.rst; the test only shows that it still runs
add_executable(compare_search_methods compare_search_methods.c)
target_include_directories(compare_search_methods PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(compare_search_methods PRIVATE searchStatic m)
else()
    target_link_libraries(compare_search_methods PRIVATE search m)
endif()
add_test(NAME search.compare_methods COMMAND compare_search_methods 20 1)

add_executable(test_search_parse
    test_search_parse.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_parse PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_parse PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_parse PRIVATE search m)
endif()
add_test(NAME search.parse COMMAND test_search_parse)

add_executable(test_search_symmetry
    test_search_symmetry.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_symmetry PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_symmetry PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_symmetry PRIVATE search m)
endif()
add_test(NAME search.symmetry COMMAND test_search_symmetry)

add_executable(test_search_optimizer
    test_search_optimizer.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_optimizer PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_optimizer PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_optimizer PRIVATE search m)
endif()
add_test(NAME search.optimizer COMMAND test_search_optimizer)

add_executable(test_search_pso
    test_search_pso.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_pso PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_pso PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_pso PRIVATE search m)
endif()
add_test(NAME search.pso COMMAND test_search_pso)

add_executable(test_search_de
    test_search_de.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_de PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_de PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_de PRIVATE search m)
endif()
add_test(NAME search.de COMMAND test_search_de)

add_executable(test_search_scan test_search_scan.c $<TARGET_OBJECTS:cleed_test_support>)
target_include_directories(test_search_scan PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_search_scan PRIVATE $<IF:$<BOOL:${WIN32}>,searchStatic,search> m)
add_test(NAME search.scan COMMAND test_search_scan)

add_executable(test_search_repeat test_search_repeat.c $<TARGET_OBJECTS:cleed_test_support>)
target_include_directories(test_search_repeat PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_search_repeat PRIVATE $<IF:$<BOOL:${WIN32}>,searchStatic,search> m)
add_test(NAME search.repeat COMMAND test_search_repeat)

add_executable(test_search_vertex_stats
    test_search_vertex_stats.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_vertex_stats PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_vertex_stats PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_vertex_stats PRIVATE search m)
endif()
add_test(NAME search.vertex_stats COMMAND test_search_vertex_stats)

add_executable(test_search_simplex
    test_search_simplex.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_search_simplex PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_search_simplex PRIVATE searchStatic m)
else()
    target_link_libraries(test_search_simplex PRIVATE search m)
endif()
add_test(NAME search.simplex_utils COMMAND test_search_simplex)

add_executable(test_rfac_spline
    test_rfac_spline.c
)
target_include_directories(test_rfac_spline PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_rfac_spline PRIVATE rfacStatic m)
else()
    target_link_libraries(test_rfac_spline PRIVATE rfac m)
endif()
add_test(NAME rfac.spline COMMAND test_rfac_spline)

# the library cleed_core, from C and from C++. The curves and the results of crfac are those of the example.
if (TARGET cleed_core AND NOT WIN32)
    set(_core cleed_core)
else()
    set(_core cleed_coreStatic)
endif()
add_executable(test_cleed_core test_cleed_core.c $<TARGET_OBJECTS:cleed_test_support>)
add_executable(test_cleed_core_cpp test_cleed_core.cpp)
set_target_properties(test_cleed_core_cpp PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
foreach(_test test_cleed_core test_cleed_core_cpp)
    target_include_directories(${_test} PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(${_test} PRIVATE ${_core} m)
endforeach()
foreach(_test test_cleed_core test_cleed_core_cpp)
    string(REPLACE "test_cleed_core" "core.c" _name ${_test})
    string(REPLACE "c_cpp" "cpp" _name ${_name})
    add_test(NAME ${_name} COMMAND ${CMAKE_COMMAND}
        "-DTEST=$<TARGET_FILE:${_test}>" "-DNSYM=$<TARGET_FILE:cleed_nsym>" "-DCRFAC=$<TARGET_FILE:crfac>"
        "-DEXAMPLE=${PROJECT_SOURCE_DIR}/examples/models/nicu" "-DPHASE=${PROJECT_SOURCE_DIR}/data/phase"
        "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/${_test}.dir" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_core.cmake")
endforeach()

# the same sources with an allocation which fails
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    get_target_property(_sources cleed_coreStatic SOURCES)
    list(TRANSFORM _sources PREPEND "${PROJECT_SOURCE_DIR}/src/cleed_core/" REGEX "^[^/:]+$")
    add_executable(test_cleed_core_memory test_cleed_core_memory.c $<TARGET_OBJECTS:cleed_test_support> ${_sources})
    target_include_directories(test_cleed_core_memory PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_compile_definitions(test_cleed_core_memory PRIVATE CLEED_CORE_VERSION="${PROJECT_VERSION}")
    target_compile_options(test_cleed_core_memory PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/fail_malloc.h")
    set_source_files_properties(test_cleed_core_memory.c PROPERTIES COMPILE_DEFINITIONS FAIL_MALLOC_OWN)
    target_link_libraries(test_cleed_core_memory PRIVATE m)
    add_test(NAME core.memory COMMAND test_cleed_core_memory)
    set_tests_properties(core.memory PROPERTIES FAIL_REGULAR_EXPRESSION "[*][*][*]|warning")
endif()

# The programs without enough memory: the same sources, but an allocation fails.
if ((CMAKE_C_COMPILER_ID MATCHES "GNU|Clang") AND NOT WIN32 AND NOT EMSCRIPTEN)
    function(add_no_memory_test NAME)               # targets with the sources of the program
        set(_sources)
        foreach(_target ${ARGN})
            get_target_property(_files ${_target} SOURCES)
            get_target_property(_folder ${_target} SOURCE_DIR)
            list(FILTER _files INCLUDE REGEX "[.]c$")
            list(TRANSFORM _files PREPEND "${_folder}/" REGEX "^[^/]+$")
            list(APPEND _sources ${_files})
        endforeach()
        list(REMOVE_DUPLICATES _sources)
        list(GET ARGN 0 _program)
        add_executable(no_memory_${NAME} fail_allocation.c ${_sources})
        target_include_directories(no_memory_${NAME} PRIVATE $<TARGET_PROPERTY:${_program},INCLUDE_DIRECTORIES>)
        target_compile_options(no_memory_${NAME} PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/fail_malloc.h")
        target_link_libraries(no_memory_${NAME} PRIVATE Threads::Threads m)
        if (WITH_BLAS AND "leedStatic" IN_LIST ARGN)            # as in src/leed_nsym
            target_compile_definitions(no_memory_${NAME} PRIVATE USE_BLAS)
            target_link_libraries(no_memory_${NAME} PRIVATE ${BLAS_LIBRARIES} ${CMAKE_DL_LIBS})
        endif()
        cleed_use_revision(no_memory_${NAME})
        foreach(_method ${METHODS})
            set(_name "${NAME}")
            if (NAME STREQUAL "csearch")
                set(_name "${NAME}_${_method}")
            endif()
            add_test(NAME no_memory.${_name} COMMAND ${CMAKE_COMMAND} -DNAME=${NAME} -DMETHOD=${_method}
                "-DPROGRAM=$<TARGET_FILE:no_memory_${NAME}>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
                "-DLEED=$<TARGET_FILE:fake_csearch_leed>" "-DRFAC=$<TARGET_FILE:fake_csearch_rfac>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_no_memory.cmake")
        endforeach()
    endfunction()
    set_source_files_properties(fail_allocation.c PROPERTIES COMPILE_DEFINITIONS FAIL_MALLOC_OWN)
    find_package(Threads REQUIRED)
    set(METHODS all)
    add_no_memory_test(latt latt latt_core)
    if (BUILD_PATT)
        add_no_memory_test(patt patt patt_core)
    endif()
    add_no_memory_test(ftsmooth ftsmooth ftsmoothLibStatic)
    add_no_memory_test(crfac crfac rfacStatic)
    add_no_memory_test(cleed_nsym cleed_nsym leedStatic)
    add_no_memory_test(cleed_sym cleed_sym leedStatic)
    set(METHODS si po sa ps de sc)
    add_no_memory_test(csearch csearch searchStatic)
endif()

# the examples of doc/library.rst
foreach(_language c cpp)
    add_executable(library_example_${_language} "${PROJECT_SOURCE_DIR}/examples/library/compare.${_language}")
    target_link_libraries(library_example_${_language} PRIVATE ${_core} m)
    add_test(NAME doc.library_${_language} COMMAND ${CMAKE_COMMAND}
        "-DEXAMPLE=$<TARGET_FILE:library_example_${_language}>" "-DDATA=${PROJECT_SOURCE_DIR}/examples/models/nicu"
        "-DPAGE=${PROJECT_SOURCE_DIR}/doc/library.rst" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_library_example.cmake")
endforeach()
set_target_properties(library_example_cpp PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
if (EMSCRIPTEN)
    foreach(_test test_cleed_core_cpp library_example_cpp)     # without this option, exceptions stop the program
        target_compile_options(${_test} PRIVATE -fexceptions)
        target_link_options(${_test} PRIVATE -fexceptions)
    endforeach()
endif()

add_executable(test_rfac_rs
    test_rfac_rs.c
)
target_include_directories(test_rfac_rs PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_rfac_rs PRIVATE rfacStatic m)
else()
    target_link_libraries(test_rfac_rs PRIVATE rfac m)
endif()
add_test(NAME rfac.rs COMMAND test_rfac_rs)

add_executable(fake_csearch_leed
    fakes/fake_csearch_leed.c
)

add_executable(fake_csearch_rfac
    fakes/fake_csearch_rfac.c
)

set(csearch_e2e_part 0)
foreach(name simplex structures settings scan)
    math(EXPR csearch_e2e_part "${csearch_e2e_part} + 1")
    add_test(
        NAME csearch.e2e_stub_${name}
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:csearch>
            -DLEED_PROGRAM=$<TARGET_FILE:fake_csearch_leed>
            -DRFAC_PROGRAM=$<TARGET_FILE:fake_csearch_rfac>
            -DINPUT=${PROJECT_SOURCE_DIR}/tests/fixtures/csearch_stub/stub.inp
            -DBULK=${PROJECT_SOURCE_DIR}/tests/fixtures/csearch_stub/stub.bul
            -DCTR=${PROJECT_SOURCE_DIR}/tests/fixtures/csearch_stub/stub.ctr
            -DOUT_BASENAME=stub_${name}
            -DPART=${csearch_e2e_part}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_csearch_e2e.cmake
    )
endforeach()

add_test(NAME csearch.files COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:csearch> -DLEED=$<TARGET_FILE:fake_csearch_leed> -DRFAC=$<TARGET_FILE:fake_csearch_rfac>
    -DLIMIT=$<AND:$<BOOL:${UNIX}>,$<NOT:$<BOOL:${EMSCRIPTEN}>>>
    -DSTUB=${PROJECT_SOURCE_DIR}/tests/fixtures/csearch_stub -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_csearch_files.cmake)

add_executable(fake_phsh fakes/fake_phsh.c)
add_test(NAME csearch.candidate_phases COMMAND ${CMAKE_COMMAND}
    -DPROGRAM=$<TARGET_FILE:csearch> -DPHSH=$<TARGET_FILE:fake_phsh> -DLEED=$<TARGET_FILE:fake_csearch_leed>
    -DRFAC=$<TARGET_FILE:fake_csearch_rfac> -DSTUB=${PROJECT_SOURCE_DIR}/tests/fixtures/csearch_stub
    -DEMSCRIPTEN_BUILD=$<BOOL:${EMSCRIPTEN}>
    -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_csearch_candidate.cmake)

if(NOT EMSCRIPTEN)
    add_test(NAME csearch.candidate_phases_phsh COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:csearch> -DLEED=$<TARGET_FILE:cleed_nsym> -DRFAC=$<TARGET_FILE:crfac>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_csearch_phsh.cmake)
    set_tests_properties(csearch.candidate_phases_phsh PROPERTIES SKIP_REGULAR_EXPRESSION "SKIPPED")
endif()

add_executable(program_without_output fakes/program_without_output.c)
add_test(
    NAME leed.angles_of_incidence
    COMMAND ${CMAKE_COMMAND}
        -DAOI_LEED=$<TARGET_FILE:caoi_leed>
        -DAOI_RFAC=$<TARGET_FILE:caoi_rfac>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCRFAC=$<TARGET_FILE:crfac>
        -DCSEARCH=$<TARGET_FILE:csearch>
        -DSILENT=$<TARGET_FILE:program_without_output>
        -DEXAMPLE=${PROJECT_SOURCE_DIR}/examples/models/nicu
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/angles of incidence"
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_angles.cmake
)

add_test(
    NAME latt.minimal_fixture
    COMMAND $<TARGET_FILE:latt>
        -h 1 -k 0 -l 0
        --input "${PROJECT_SOURCE_DIR}/tests/fixtures/minimal.latt"
        --max-layers 1
        --max-cells 1
        --max-atoms 8
)
set_tests_properties(latt.minimal_fixture PROPERTIES
    PASS_REGULAR_EXPRESSION "Ca"
)

# The input file must stay, and an incomplete output is an error.
add_test(NAME latt.options COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:latt>
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_latt_options.cmake")
add_test(NAME latt.same_file COMMAND ${CMAKE_COMMAND} "-DLATT=$<TARGET_FILE:latt>"
    "-DINPUT=${PROJECT_SOURCE_DIR}/examples/models/nicu/Ni111_Cu.bul" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/latt same file"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_latt_same_file.cmake")
if(UNIX AND NOT EMSCRIPTEN)
    add_test(NAME latt.full_disk COMMAND sh -c
        "trap '' XFSZ; ulimit -f 1; '$<TARGET_FILE:latt>' -h 1 -k 1 -l 1 -a 3.52 -t fcc -n Ni -o full.xyz; echo status $?")
    add_test(NAME latt.full_disk_stdout COMMAND sh -c
        "trap '' XFSZ; ulimit -f 1; '$<TARGET_FILE:latt>' -h 1 -k 1 -l 1 -a 3.52 -t fcc -n Ni 2>&1 > full.txt; echo status $?")
    set_tests_properties(latt.full_disk latt.full_disk_stdout PROPERTIES
        PASS_REGULAR_EXPRESSION "could not write the output.*status 1")
endif()

add_executable(latt_neighbours latt_neighbours.c)
if(NOT MSVC)
    target_link_libraries(latt_neighbours PRIVATE m)
endif()
add_test(
    NAME latt.crystal
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:latt>
        -DNEIGHBOURS=$<TARGET_FILE:latt_neighbours>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_latt_crystal.cmake
)

add_test(
    NAME latt.example_tio2_110
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:latt>
        -DINPUT=${PROJECT_SOURCE_DIR}/examples/latt/TiO2_110_1x1.latt
        -DH=1 -DK=1 -DL=0
        -DOUT_BASENAME=tio2_110_1x1
        -DNEEDLES_PIPE=Read lattice input from file|pb: Ti|pb: O|il:
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_latt_example.cmake
)

add_test(
    NAME latt.example_re_0001
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:latt>
        -DINPUT=${PROJECT_SOURCE_DIR}/examples/latt/Re_0001.latt
        -DH=0 -DK=0 -DL=1
        -DOUT_BASENAME=re_0001
        -DNEEDLES_PIPE=Read lattice input from file|pb: Re|il:
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_latt_example.cmake
)

if (BUILD_PATT)
    # The spots, compared with an independent calculation (patt_reference.py), and all input files of the
    # examples. The files of this list are no input files: figures of old versions and a help text.
    file(GLOB patt_examples ${PROJECT_SOURCE_DIR}/examples/patt/*.patt)
    set(patt_no_input haitham.patt hcp0001_1x1.patt pattern.2r3.patt pattern.benz.patt pattern.info.patt
        pattern.os.patt pattern.out.patt pattern.r7.patt test.out.patt)
    foreach(name ${patt_no_input})
        list(REMOVE_ITEM patt_examples ${PROJECT_SOURCE_DIR}/examples/patt/${name})
    endforeach()
    add_executable(test_patt_pattern
        test_patt_pattern.c
        $<TARGET_OBJECTS:patt_core>
        $<TARGET_OBJECTS:cleed_test_support>
    )
    target_include_directories(test_patt_pattern PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_patt_pattern PRIVATE m)
    add_test(NAME patt.spots COMMAND test_patt_pattern ${patt_examples})

    add_executable(test_patt_draw
        test_patt_draw.c
        $<TARGET_OBJECTS:patt_core>
        $<TARGET_OBJECTS:cleed_test_support>
    )
    target_include_directories(test_patt_draw PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_patt_draw PRIVATE m)
    add_test(NAME patt.figure COMMAND test_patt_draw ${PROJECT_SOURCE_DIR}/examples/patt)

    if(NOT EMSCRIPTEN)
        find_program(GHOSTSCRIPT NAMES gs gswin64c gswin32c)
        mark_as_advanced(GHOSTSCRIPT)
    endif()
    add_test(NAME patt.program COMMAND ${CMAKE_COMMAND} "-DPATT=$<TARGET_FILE:patt>"
        "-DEXAMPLES=${PROJECT_SOURCE_DIR}/examples/patt" "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/patt files"
        "-DGS=$<$<BOOL:${GHOSTSCRIPT}>:${GHOSTSCRIPT}>" "-DNO_INPUT=${patt_no_input}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_patt.cmake")
    if(UNIX AND NOT EMSCRIPTEN)
        foreach(ending ps svg)
            add_test(NAME patt.full_disk_${ending} COMMAND sh -c
                "trap '' XFSZ; ulimit -f 1; '$<TARGET_FILE:patt>' -i '${PROJECT_SOURCE_DIR}/examples/patt/fcc111.r3.patt' -o patt_full.${ending}; echo status $?")
            set_tests_properties(patt.full_disk_${ending} PROPERTIES
                PASS_REGULAR_EXPRESSION "error [(]patt[)]: .*status 1")
        endforeach()
        add_test(NAME patt.full_disk_stdout COMMAND sh -c
            "trap '' XFSZ; ulimit -f 1; '$<TARGET_FILE:patt>' -i '${PROJECT_SOURCE_DIR}/examples/patt/fcc111.r3.patt' 2>&1 > patt_full.txt; echo status $?")
        set_tests_properties(patt.full_disk_stdout PROPERTIES
            PASS_REGULAR_EXPRESSION "error [(]patt[)]: .*status 1")
    endif()
endif()

if (BUILD_MKIV)
add_test(
    NAME mkiv.help
    COMMAND $<TARGET_FILE:mkiv> -h
)
set_tests_properties(mkiv.help PROPERTIES
    PASS_REGULAR_EXPRESSION "Syntax:"
)

add_executable(leed_image leed_image.c)
if(NOT MSVC)
    target_link_libraries(leed_image PRIVATE m)
endif()
add_test(
    NAME mkiv.images
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:mkiv>
        -DIMAGE=$<TARGET_FILE:leed_image>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_mkiv.cmake
)

add_executable(mkiv_image mkiv_image.c)
add_test(
    NAME mkiv.cases
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:mkiv>
        -DIMAGE=$<TARGET_FILE:mkiv_image>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_mkiv_cases.cmake
)
# known spots with different sizes and positions, compared with exact sums
add_executable(mkiv_exact mkiv_exact.c)
if(UNIX)
    target_link_libraries(mkiv_exact m)
endif()
add_test(
    NAME mkiv.exact
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:mkiv>
        -DEXACT=$<TARGET_FILE:mkiv_exact>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_mkiv_exact.cmake
)
add_test(
    NAME mkiv.version
    COMMAND $<TARGET_FILE:mkiv> -V
)
set_tests_properties(mkiv.version PROPERTIES
    PASS_REGULAR_EXPRESSION "version"
)
endif()

add_executable(test_leed_inputs
    test_leed_inputs.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_leed_inputs PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_leed_inputs PRIVATE leedStatic m)
else()
    target_link_libraries(test_leed_inputs PRIVATE leed m)
endif()
add_test(NAME leed.inputs COMMAND test_leed_inputs)
add_test(NAME leed.last_phase_value
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:test_leed_inputs> -DMODE=oracle
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_phase_regression.cmake)
foreach(mode comment-newline comment-over-newline row-newline row-eof row-over-newline row-over-eof comment-crlf comment-over-crlf row-crlf row-over-crlf)
    add_test(NAME leed.phase_limit_${mode}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:test_leed_inputs> -DMODE=limit-${mode}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_phase_regression.cmake)
    set_tests_properties(leed.phase_limit_${mode} PROPERTIES RESOURCE_LOCK phase_line_limit_file)
endforeach()
foreach(mode nul ctrl-z)
    add_test(NAME leed.phase_control_${mode}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:test_leed_inputs> -DMODE=control-${mode}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_phase_regression.cmake)
    set_tests_properties(leed.phase_control_${mode} PROPERTIES RESOURCE_LOCK phase_control_file)
endforeach()
if(UNIX AND NOT EMSCRIPTEN)
    add_executable(test_phase_read_failure test_phase_read_failure.c)
    target_include_directories(test_phase_read_failure PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_phase_read_failure PRIVATE leed m)
    foreach(mode header energy row)
        add_test(NAME leed.read_error_${mode}
            COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:test_phase_read_failure> -DMODE=${mode}
                -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_phase_regression.cmake)
    endforeach()
endif()
# files with the matrix of an atom which contain only comments, too few numbers, or m > l
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/only_comments.dat" "# 1 2.\n# text\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/short_line.dat" "1 2.\n1 -1 1 1 0 0 0.5 -0.25\n1 -1 1 0 0 0\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/wrong_m.dat" "1 2.\n1 -1 1 1 0 0 0.5 -0.25\n1 -30 1 1 0 0 0.5 -0.25\n")
foreach(name only_comments short_line wrong_m)
    add_test(NAME leed.inputs_${name}
        COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:test_leed_inputs>"
            "-DFLAG=${CMAKE_CURRENT_BINARY_DIR}/${name}.dat"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_missing_value.cmake")
endforeach()

add_executable(test_leed_lattice_sum
    test_leed_lattice_sum.c
    $<TARGET_OBJECTS:cleed_test_support>
)
target_include_directories(test_leed_lattice_sum PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_leed_lattice_sum PRIVATE leedStatic m)
else()
    target_link_libraries(test_leed_lattice_sum PRIVATE leed m)
endif()
add_test(NAME leed.lattice_sum COMMAND test_leed_lattice_sum)

add_executable(test_rfac_lorentz
    test_rfac_lorentz.c
    ${PROJECT_SOURCE_DIR}/src/rfac/crflorentz.c
    ${PROJECT_SOURCE_DIR}/src/rfac/crfsort.c
)
target_include_directories(test_rfac_lorentz PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_rfac_lorentz PRIVATE m)
add_test(NAME crfac.lorentz COMMAND test_rfac_lorentz)

add_test(
    NAME crfac.curves
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:crfac>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_crfac.cmake
)
add_test(
    NAME cleed.options
    COMMAND ${CMAKE_COMMAND}
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DAUTO=$<TARGET_FILE:cleed>
        -DCSEARCH=$<TARGET_FILE:csearch>
        -DCRFAC=$<TARGET_FILE:crfac>
        -DEXAMPLE=${PROJECT_SOURCE_DIR}/examples/models/nicu
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_cleed_options.cmake
)
add_test(
    NAME crfac.options
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:crfac> -DDEBUG=$<CONFIG:Debug>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_crfac_options.cmake
)
add_test(
    NAME cleed.revision
    COMMAND ${CMAKE_COMMAND}
        -DSCRIPT=${PROJECT_SOURCE_DIR}/CMakeModules/CleedRevision.cmake
        -DHEADER=${CLEED_REVISION_HEADER}
        "-DGIT=$<$<BOOL:${CLEED_GIT}>:${CLEED_GIT}>"
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DCRFAC=$<TARGET_FILE:crfac>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_revision.cmake
)
add_test(
    NAME ftsmooth.data
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:ftsmooth>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_ftsmooth.cmake
)
# Results which are not complete are an error, in a file and in the output. (latt, patt, mkiv and csearch have own tests.)
if(UNIX AND NOT EMSCRIPTEN)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/full.dat" "10 1\n14 3\n18 2\n22 5\n26 1\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/full.ctr" "ef=full.dat:ti=(0,0):id=1:wt=1.\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/full.res" "#en 5\n#bn 1\n#bi 0 0. 0. 0\n10 1\n14 3\n18 2\n22 5\n26 1\n")
    set(_leed "${PROJECT_SOURCE_DIR}/examples/models/nicu/Ni111_Cu")
    file(READ "${_leed}.bul" _bulk)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/full.bul" "${_bulk}\nsa: 2\nipt: 1 0. 0.\nipt: 2 0. 5.\n")
    set(_leed -i "'${_leed}.inp'" -b full.bul -o)
    foreach(_test "cleed_nsym;${_leed}" "cleed_sym;${_leed}" "caoi_leed;${_leed}" "ftsmooth;-m;s;-c;0.4;-i;full.dat;-o"
            "ftsmooth;-m;s;-c;0.4;-i;full.dat" "crfac;-t;full.res;-c;full.ctr;-o" "crfac;-t;full.res;-c;full.ctr"
            "debye;-D;343;-M;63.546;-o" "debye;-D;343;-M;63.546")
        list(POP_FRONT _test _program)
        set(_name "${_program}.full_disk")
        set(_output "full_${_program}.txt")
        if(NOT "-o" IN_LIST _test)
            set(_name "${_name}_stdout")
            set(_output "> full_${_program}_stdout.txt")
        endif()
        list(JOIN _test " " _test)
        add_test(NAME ${_name} COMMAND sh -c
            "trap '' XFSZ; ulimit -f 0; '$<TARGET_FILE:${_program}>' ${_test} 2>&1 ${_output}; echo status $?")
        set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "error [(][a-zA-Z_]+[)]:? [^\n]*writ.*status 1"
            ENVIRONMENT "CLEED_PHASE=${PROJECT_SOURCE_DIR}/data/phase;CAOI_LEED=$<TARGET_FILE:cleed_nsym>")
    endforeach()
endif()

add_executable(leed_compare leed_compare.c)
if(UNIX)
    target_link_libraries(leed_compare m)
endif()

set(models ${PROJECT_SOURCE_DIR}/examples/models)
function(add_leed_example name input bulk)
    add_test(
        NAME leed.example_${name}
        COMMAND ${CMAKE_COMMAND}
            -DSYM=$<TARGET_FILE:cleed_sym>
            -DNSYM=$<TARGET_FILE:cleed_nsym>
            -DCOMPARE=$<TARGET_FILE:leed_compare>
            -DINPUT=${input}
            -DBULK=${bulk}
            -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -DNAME=${name}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_leed_example.cmake
    )
endfunction()
add_leed_example(r7hcp ${models}/rubenz/r7hcp.inp ${models}/rubenz/r7hcp.bul)
add_leed_example(Ni111_Cu ${models}/nicu/Ni111_Cu.inp ${models}/nicu/Ni111_Cu.bul)
add_leed_example(Ni111_2x2O ${models}/nio/Ni111_2x2O.inp ${models}/nio/Ni111_2x2O.bul)
add_executable(test_leed_bulk_matrices test_leed_bulk_matrices.c)
target_include_directories(test_leed_bulk_matrices PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_leed_bulk_matrices PRIVATE leedStatic m)
else()
    target_link_libraries(test_leed_bulk_matrices PRIVATE leed m)
endif()
add_test(NAME leed.bulk_matrices COMMAND test_leed_bulk_matrices)

foreach(name nicu/Ni111_Cu nio/Ni111_2x2O mirror)
    set(model ${name})
    set(mirror "")
    if(name STREQUAL "mirror")
        set(model nicu/Ni111_Cu)
        set(mirror "sm: 0. 1.")
    endif()
    get_filename_component(label ${name} NAME)
    add_test(
        NAME leed.bulk_matrices_${label}
        COMMAND ${CMAKE_COMMAND}
            -DSYM=$<TARGET_FILE:cleed_sym>
            -DINPUT=${models}/${model}.inp
            -DBULK=${models}/${model}.bul
            -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -DNAME=${label}
            "-DMIRROR=${mirror}"
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_bulk_matrices.cmake
    )
endforeach()
add_test(
    NAME leed.symmetry
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DAUTO=$<TARGET_FILE:cleed>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_symmetry.cmake
)
add_test(
    NAME leed.mirror_planes
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_mirror_planes.cmake
)
add_test(
    NAME leed.close_layers
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_close_layers.cmake
)
add_test(
    NAME leed.mixed_sites
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_mixed_sites.cmake
)
# bulk repeat vector with a component parallel to the surface
add_leed_example(Si111_Er_r1 ${models}/sier/Si111_Er.inp ${models}/sier/Si111_Er_r1.bul)
# layer across the boundary of the bulk unit cell
add_leed_example(Si111_merged ${models}/sier/Si111_Er.inp
    ${PROJECT_SOURCE_DIR}/tests/fixtures/Si111_merged.bul)

foreach(name nicu/Ni111_Cu nio/Ni111_2x2O)
    get_filename_component(label ${name} NAME)
    add_test(
        NAME leed.threads_${label}
        COMMAND ${CMAKE_COMMAND}
            -DSYM=$<TARGET_FILE:cleed_sym>
            -DNSYM=$<TARGET_FILE:cleed_nsym>
            -DINPUT=${models}/${name}.inp
            -DBULK=${models}/${name}.bul
            -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -DNAME=${label}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_threads.cmake
    )
    add_test(
        NAME leed.parts_${label}
        COMMAND ${CMAKE_COMMAND}
            -DSYM=$<TARGET_FILE:cleed_sym>
            -DNSYM=$<TARGET_FILE:cleed_nsym>
            -DCLEED=$<TARGET_FILE:cleed>
            -DCRFAC=$<TARGET_FILE:crfac>
            -DINPUT=${models}/${name}.inp
            -DBULK=${models}/${name}.bul
            -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -DNAME=${label}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_parts.cmake
    )
endforeach()
add_executable(test_leed_energies test_leed_energies.c)
target_include_directories(test_leed_energies PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_leed_energies PRIVATE leedStatic m)
else()
    target_link_libraries(test_leed_energies PRIVATE leed m)
endif()
add_executable(test_leed_layer_cache test_leed_layer_cache.c)
target_include_directories(test_leed_layer_cache PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
if (WIN32)
    target_link_libraries(test_leed_layer_cache PRIVATE leedStatic m)
else()
    target_link_libraries(test_leed_layer_cache PRIVATE leed m)
endif()
add_test(NAME leed.layer_cache COMMAND test_leed_layer_cache)
add_executable(test_leed_lattice_basis test_leed_lattice_basis.c)
target_include_directories(test_leed_lattice_basis PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_leed_lattice_basis PRIVATE leedStatic m)
add_test(NAME leed.lattice_basis COMMAND test_leed_lattice_basis)
add_executable(test_leed_symmetric_lattice test_leed_symmetric_lattice.c)
target_include_directories(test_leed_symmetric_lattice PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_leed_symmetric_lattice PRIVATE leedStatic m)
add_test(NAME leed.symmetric_lattice COMMAND test_leed_symmetric_lattice)
add_executable(test_leed_layers test_leed_layers.c)
target_include_directories(test_leed_layers PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_leed_layers PRIVATE leedStatic m)
add_test(NAME leed.layers COMMAND test_leed_layers)
add_executable(test_leed_matrix test_leed_matrix.c)
target_include_directories(test_leed_matrix PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_leed_matrix PRIVATE leedStatic m)
if (WITH_BLAS)
    target_compile_definitions(test_leed_matrix PRIVATE USE_BLAS)
endif()
if (NOT MSVC)
    # the test looks for NaN, also in a MinSizeRel build
    target_compile_options(test_leed_matrix PRIVATE -fno-fast-math)
endif()
add_test(NAME leed.matrix COMMAND test_leed_matrix)
# the programs do not use the function leed_ld_potstep
add_executable(test_leed_potstep test_leed_potstep.c)
target_include_directories(test_leed_potstep PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
target_link_libraries(test_leed_potstep PRIVATE leedStatic m)
add_test(NAME leed.potential_step COMMAND test_leed_potstep)
if (NOT MSVC)
    # complex numbers of C99
    add_executable(test_leed_single_scattering test_leed_single_scattering.c)
    target_include_directories(test_leed_single_scattering PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_leed_single_scattering PRIVATE leedStatic m)
    add_test(NAME leed.single_scattering COMMAND test_leed_single_scattering)
    add_executable(test_leed_bessel test_leed_bessel.c)
    target_include_directories(test_leed_bessel PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_leed_bessel PRIVATE leedStatic m)
    add_test(NAME leed.bessel COMMAND test_leed_bessel)
endif()
foreach (program leed_nsym search)
    add_executable(test_debye_${program} test_debye.c ${CMAKE_SOURCE_DIR}/src/${program}/linpdebtemp.c)
    target_include_directories(test_debye_${program} PRIVATE ${CLEED_TEST_INCLUDE_DIRS})
    target_link_libraries(test_debye_${program} PRIVATE leedStatic m)
    add_test(NAME leed.debye_${program} COMMAND test_debye_${program})
endforeach()
if (NOT MSVC)
    # these tests look for NaN, also in a MinSizeRel build
    foreach (test lattice_basis single_scattering bessel potstep)
        target_compile_options(test_leed_${test} PRIVATE -fno-fast-math)
    endforeach()
    foreach (program leed_nsym search)
        target_compile_options(test_debye_${program} PRIVATE -fno-fast-math)
    endforeach()
endif()
add_test(
    NAME leed.energies
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:test_leed_energies>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_energies.cmake
)
add_test(NAME leed.energies_parts COMMAND test_leed_energies parts)

add_test(
    NAME leed.bulk_stacking
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_bulk_stacking.cmake
)

add_test(
    NAME leed.bulk_cells
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_bulk_cells.cmake
)

add_test(
    NAME leed.right_angle
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCOMPARE=$<TARGET_FILE:leed_compare>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_right_angle.cmake
)

string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type)
string(FIND "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${build_type}}" "fast" fast_math) # -ffast-math, -Ofast
if(fast_math EQUAL -1)
    set(fast_math OFF)
else()
    set(fast_math ON)
endif()
add_test(
    NAME leed.beam_list
    COMMAND ${CMAKE_COMMAND}
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -DFAST_MATH=${fast_math}
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_beam_list.cmake
)

# Radial displacement of copper at 293 K from the integral of the Debye model; at
# 1000 K it is nearly 3 * sqrt(T / (m kB)) * hbar / T_D = 0.2417.
# The arguments are separated by "|"; a unit can follow the number.
function(add_debye_test name expected arguments)
    add_test(NAME debye.${name}
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:debye>
            "-DARGUMENTS=${arguments}"
            "-DINPUT=${ARGN}"
            "-DEXPECTED=${expected}"
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_debye.cmake
    )
endfunction()
add_debye_test(default "0.1332" "-D|343|-M|63.546")
add_debye_test(units "0.1332" "-D|343 K|-M|63.546 Da|-T|293K")
add_debye_test(temperature "0.2420" "-T|1000|-D|343|-M|63.546")
add_debye_test(zero "0.0707" "-T|0|-D|343|-M|63.546")
add_debye_test(nearly_zero "0.0707" "-T|1e-200|-D|343|-M|63.546")
add_debye_test(last_value "0.1332" "-M|x|-D|343|-M|63.546")
add_debye_test(kilograms "0.2420" "--kg|-T|1000|-D|343|-M|1.055206e-25")
add_debye_test(kilograms_last "0.2420" "-T|1000|-D|343|-M|1.055206e-25|--kg")
add_debye_test(kilograms_unit "0.2420" "--kg|-T|1000|-D|343|-M|1.055206e-25 kg")
add_debye_test(unit_kilograms_without_option "error" "-T|1000|-D|343|-M|1.055206e-25 kg")
add_debye_test(unit_dalton_with_kilograms "error" "--kg|-T|1000|-D|343|-M|63.546 Da")
add_debye_test(wrong_unit "error" "-T|20 C|-D|343|-M|63.546")
add_debye_test(input "0.1332" "" "63.546 Da|x|293|343 K")
add_debye_test(input_mass "0.1332" "-D|343" "63.546|293")
add_debye_test(wrong_mass "error" "-D|343|-M|x")
add_debye_test(wrong_number "error" "-D|343|-M|63,546")
add_debye_test(wrong_debye_temperature "error" "-D|0|-M|63.546")
add_debye_test(wrong_temperature "error" "-T|-5|-D|343|-M|63.546")

# An option without its value must give an error message, not a crash.
# (PASS_REGULAR_EXPRESSION alone would ignore the exit status.)
if (BUILD_MKIV)
    set(mkiv_options mkiv:-b mkiv:-B mkiv:-i mkiv:-m mkiv:-o mkiv:-p mkiv:-P)
endif()
if (BUILD_PATT)
    set(patt_options patt:-i patt:-o patt:-f patt:-t patt:-fn patt:--header patt:-e patt:-rg patt:-rs patt:--index)
endif()
foreach(option ${mkiv_options} ${patt_options}
    cleed_sym:-b cleed_sym:-i cleed_sym:-o cleed_sym:-r cleed_sym:-w
    cleed_nsym:-b cleed_nsym:-i cleed_nsym:-o
    latt:-a latt:-b latt:-c latt:-d latt:-k latt:-l latt:-n latt:-o latt:-s latt:-t
    debye:-D debye:-M debye:-T debye:-o ftsmooth:-c ftsmooth:-i ftsmooth:-o ftsmooth:-r)
    string(REPLACE ":" ";" pair "${option}")
    list(GET pair 0 program)
    list(GET pair 1 flag)
    add_test(
        NAME args.${program}${flag}
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:${program}>
            -DFLAG=${flag}
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_missing_value.cmake
    )
endforeach()

add_test(
    NAME args.crfac-no-theory
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:crfac>
        "-DFLAG=-c;missing.ctr"
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_missing_value.cmake
)
foreach(program cleed_sym cleed_nsym)
    add_test(
        NAME args.${program}-option-as-value
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${program}>
            "-DFLAG=-b;-i;x.inp"
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_missing_value.cmake
    )
endforeach()
foreach(program cleed_sym cleed_nsym)
    add_test(
        NAME leed.atom_lines_${program}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${program}> -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_atom_lines.cmake
    )
    add_test(
        NAME leed.long_lines_${program}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${program}>
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_long_lines.cmake
    )
    add_test(
        NAME leed.keywords_${program}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${program}> -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
            -DMODELS=${PROJECT_SOURCE_DIR}/examples/models
            -DPIPES=$<AND:$<BOOL:${UNIX}>,$<NOT:$<BOOL:${EMSCRIPTEN}>>>
            -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_keywords.cmake
    )
endforeach()
add_test(
    NAME leed.potential
    COMMAND ${CMAKE_COMMAND}
        -DSYM=$<TARGET_FILE:cleed_sym>
        -DNSYM=$<TARGET_FILE:cleed_nsym>
        -DCSEARCH=$<TARGET_FILE:csearch>
        -DCRFAC=$<TARGET_FILE:crfac>
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -DDIR=${CMAKE_CURRENT_BINARY_DIR}/potential
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_potential.cmake
)
# RF_HELP_FILE: a text for crfac -h; the built-in help if there is no such file
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/crfac_help.txt" "help of the laboratory: 100%s\n")
add_test(NAME args.crfac-help-file COMMAND crfac -h)
add_test(NAME args.crfac-help-no-file COMMAND crfac -h)
set_tests_properties(args.crfac-help-file PROPERTIES PASS_REGULAR_EXPRESSION "help of the laboratory: 100%s"
    FAIL_REGULAR_EXPRESSION "SYNTAX:"
    ENVIRONMENT "RF_HELP_FILE=${CMAKE_CURRENT_BINARY_DIR}/crfac_help.txt")
set_tests_properties(args.crfac-help-no-file PROPERTIES PASS_REGULAR_EXPRESSION "SYNTAX:"
    ENVIRONMENT "RF_HELP_FILE=${CMAKE_CURRENT_BINARY_DIR}/no_such_file.txt")
add_test(
    NAME args.crfac-missing-file
    COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:crfac>
        "-DFLAG=-c;missing.ctr;-t;missing.res"
        -DMESSAGE_ON_STDOUT=1
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_missing_value.cmake
)

add_test(
    NAME doc.start_here
    COMMAND ${CMAKE_COMMAND}
        -DPAGE=${PROJECT_SOURCE_DIR}/doc/start_here.rst
        "-DCONTROL_OUTPUT=$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>"
        -DEXAMPLE=${PROJECT_SOURCE_DIR}/examples/models/nicu
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -DCLEED_NSYM=$<TARGET_FILE:cleed_nsym>
        -DCRFAC=$<TARGET_FILE:crfac>
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_start_here.cmake
)

add_test(
    NAME doc.manual_examples
    COMMAND ${CMAKE_COMMAND}
        -DMANUAL=${PROJECT_SOURCE_DIR}/doc/manual
        -DPHASE=${PROJECT_SOURCE_DIR}/data/phase
        -DSIER=${PROJECT_SOURCE_DIR}/examples/models/sier
        -DCLEED_NSYM=$<TARGET_FILE:cleed_nsym>
        -DCLEED_SYM=$<TARGET_FILE:cleed_sym>
        -DCRFAC=$<TARGET_FILE:crfac>
        -DCSEARCH=$<TARGET_FILE:csearch>
        "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/manual examples"
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_manual_examples.cmake
)

set(contact_programs)
foreach(program cleed cleed_nsym cleed_sym crfac csearch latt ftsmooth caoi_leed caoi_rfac mkiv)
    if(TARGET ${program})
        list(APPEND contact_programs "$<TARGET_FILE:${program}>")
    endif()
endforeach()
add_test(
    NAME doc.contact
    COMMAND ${CMAKE_COMMAND}
        "-DPROGRAMS=${contact_programs}"
        -DSOURCE=${PROJECT_SOURCE_DIR}
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_contact.cmake
)

add_test(
    NAME install
    COMMAND ${CMAKE_COMMAND}
        -DBUILD=${CMAKE_BINARY_DIR}
        -DCONFIG=$<CONFIG>
        -DMKIV=${BUILD_MKIV}
        -DPATT=${BUILD_PATT}
        "-DCC=$<$<NOT:$<OR:$<BOOL:${WIN32}>,$<BOOL:${EMSCRIPTEN}>>>:${CMAKE_C_COMPILER}>"
        "-DC_COMPILER=${CMAKE_C_COMPILER}"
        "-DGENERATOR=$<$<NOT:$<BOOL:${EMSCRIPTEN}>>:${CMAKE_GENERATOR}>"
        "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
        "-DCXX=${CMAKE_CXX_COMPILER}"
        "-DCFLAGS=${CMAKE_C_FLAGS}"
        "-DCXXFLAGS=${CMAKE_CXX_FLAGS}"
        "-DSYSROOT=${CMAKE_OSX_SYSROOT}"
        -P ${PROJECT_SOURCE_DIR}/tests/cmake/run_install.cmake
)

if (UNIX AND NOT CMAKE_CROSSCOMPILING)
    add_test(NAME build.options COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}"
        "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/options" "-DGENERATOR=${CMAKE_GENERATOR}"
        "-DMAKE=${CMAKE_MAKE_PROGRAM}" "-DCC=${CMAKE_C_COMPILER}" "-DCXX=${CMAKE_CXX_COMPILER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_options.cmake")
endif()

# the scripts which set the environment variables (bash, zsh, csh and Python, as far as they are there)
if (UNIX)
    find_program(CLEED_PYTHON3 python3)
    mark_as_advanced(CLEED_PYTHON3)
    if (NOT CLEED_PYTHON3)
        set(CLEED_PYTHON3 "")
    endif()
    add_test(NAME scripts.set_env COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/test_set_env.sh"
        "${PROJECT_SOURCE_DIR}/src/scripts" "${CMAKE_CURRENT_BINARY_DIR}/set env" ${CLEED_PYTHON3})
endif()

if (EMSCRIPTEN)
    # these need two threads
    set_tests_properties(leed.threads_Ni111_Cu leed.threads_Ni111_2x2O leed.energies
        PROPERTIES DISABLED TRUE)
endif()

# The graphical programs, without a screen
if (WITH_QT AND TARGET Qt6::Widgets AND NOT WIN32)
    add_library(gui_window_test SHARED gui/window_test.cpp)
    target_link_libraries(gui_window_test PRIVATE Qt6::Widgets)
    set_target_properties(gui_window_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
    if (APPLE)
        set(preload DYLD_INSERT_LIBRARIES)
    else()
        set(preload LD_PRELOAD)
    endif()

    # name, program, expected output, [variables]
    function(add_gui_test name program expected)
        add_test(NAME gui.${name} COMMAND ${program})
        set_tests_properties(gui.${name} PROPERTIES
            PASS_REGULAR_EXPRESSION "${expected}" FAIL_REGULAR_EXPRESSION "test failed" TIMEOUT 60
            ENVIRONMENT "${preload}=$<TARGET_FILE:gui_window_test>;QT_QPA_PLATFORM=offscreen;${ARGN}")
    endfunction()

    # the pattern: fractional spots of the superstructures
    set(open "GUI_TEST_CALL=loadFile ${PROJECT_SOURCE_DIR}/examples/patt")
    set(own "GUI_TEST_CALL=loadFile ${CMAKE_CURRENT_SOURCE_DIR}/gui")
    set(build "GUI_TEST_CALL=loadFile ${CMAKE_CURRENT_BINARY_DIR}")
    set(pictures "${CMAKE_CURRENT_BINARY_DIR}/gui pictures")
    file(MAKE_DIRECTORY "${pictures}")
    add_gui_test(patt patt-gui "window 'pattern - LEED simulator', 0 items" "GUI_TEST_CALL=click actionRedraw")
    # name, file, spot, number of these spots and their place
    function(add_spot_test name file spot number)
        # (less than a million items)
        add_gui_test(patt_${name} patt-gui "', [1-9][0-9]?[0-9]?[0-9]?[0-9]?[0-9]? items, ${number}.*, status 'Loaded" "${file}" "GUI_TEST_LABEL=${spot}")
    endfunction()
    add_spot_test(2x1 "${open}/fcc100.2x1.patt" "-1/2, 0" "1 labels '-1/2, 0' at left")
    add_spot_test(r3 "${open}/fcc111.r3.patt" "-1/3, 2/3" "1 labels '-1/3, 2/3' at right top")
    add_spot_test(r3_no_half "${open}/fcc111.r3.patt" "1/2, 1/2" "0 labels")
    # the first reciprocal lattice vector points to the right and down, the second one up
    add_spot_test(first_vector "${open}/fcc111.r3.patt" "1,0" "1 labels '1,0' at right bottom")
    add_spot_test(second_vector "${open}/fcc111.r3.patt" "0,1" "1 labels '0,1' at right top")
    # three domains, each rotated by 120 degrees from the one before
    foreach(spot "1/2, 0" "0, 1/2" "1/2, 1/2")
        string(MAKE_C_IDENTIFIER "domains_${spot}" name)
        add_spot_test(${name} "${open}/hcp001.2x1.patt" "${spot}" "1 labels")
    endforeach()
    add_spot_test(rotated_twice "${own}/domains.patt" "1/2, 0" "2 labels")
    add_spot_test(rotated_once "${own}/domains.patt" "0, 1/2" "1 labels")
    add_spot_test(second_matrix "${own}/domains.patt" "1/3, 0" "1 labels")
    add_spot_test(more_than_the_number "${own}/domains.patt" "1/5, 0" "0 labels")
    add_spot_test(incommensurate "${open}/fcc111.CrO_6.patt" "1,0" "1 labels")
    # files which do not describe a pattern: a picture, only comments, a missing domain
    add_gui_test(patt_wrong_file patt-gui "no lattice vectors.* 0 items" "${open}/haitham.patt")
    # not a number, a cell which would need millions of spots, no angle, and numbers of the spots above 100
    set(pattern "1 0\n0 1\n1.1\n2\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nan.patt" "nan 0\n0 1\n1.1\n1\n2 0\n0 1\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/inf.patt" "${pattern}inf 0\n0 1\nR90\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/narrow.patt" "100000 0\n0 1\n1.1\n1\n1 0\n0 1\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/angle.patt" "${pattern}2 0\n0 1\nR+.-\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/large.patt" "${pattern}120 0\n0 1\nR90\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/half.patt" "${pattern}2 0\n0 0.5\nR180\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/scattering.patt" "${pattern}100.2 0\n0 100.2\nR30\n")
    add_gui_test(patt_nan patt-gui "no lattice vectors.* 0 items" "${build}/nan.patt")
    add_gui_test(patt_inf patt-gui "no valid domain number 1 of 2.* 0 items" "${build}/inf.patt")
    add_gui_test(patt_narrow patt-gui "too narrow.* 0 items" "${build}/narrow.patt")
    add_gui_test(patt_angle patt-gui "no valid angle in the line R.* 0 items" "${build}/angle.patt")
    add_spot_test(index_above_100 "${build}/large.patt" "5/6, 0" "1 labels")
    add_spot_test(half_unit_cell "${build}/half.patt" "0.50,0.00" "[12] labels")
    # a sum of a spot of the substrate and one of the superstructure: 200/1.1 * (1 + 1/3.3)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/sums.patt" "1 0\n0 1\n1.1\n1\n3.3 0\n0 3.3\n")
    add_gui_test(patt_multiple_scattering patt-gui " 1 circles" "${build}/sums.patt" "GUI_TEST_SPOT=236.9,0")
    # at most 10000 spots of the superstructure, and as many of multiple scattering
    add_gui_test(patt_large_incommensurate patt-gui "', [23][0-9][0-9][0-9][0-9] items, 1 labels.*'Loaded"
        "${build}/scattering.patt" "GUI_TEST_LABEL=1,0")
    # a mirrored domain: 3/7 a1* - 2/7 a2* = (67.5, -39.0) - (45.0, 26.0) = (22.5, -65.0)
    add_spot_test(mirrored "${open}/hcp001.wu7.patt" "3/7, -2/7" "1 labels '3/7, -2/7' at right bottom")
    # the same with left-handed lattice vectors: here a1* points up
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/left.patt" "0 1\n1 0\n1.1\n1\n2 0\n0 1\n")
    add_spot_test(left_handed "${build}/left.patt" "1/2, 0" "1 labels '1/2, 0' at left top")
    # a rotation by +30 degrees
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/turned.patt" "${pattern}2 0\n0 1\nR30\n")
    add_spot_test(turned "${build}/turned.patt" "0.43,0.25" "1 labels")
    add_spot_test(turned_back "${build}/turned.patt" "0.43,-0.25" "0 labels")
    # long vectors which describe a small cell, no domain at all, a determinant near 0, a small unit of length
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/long.patt" "1 0\n0 1\n1.1\n1\n1 50\n0 2\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/clean.patt" "1 0\n0 1\n1.1\n0\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/flat.patt" "1 0\n0 1\n1.1\n1\n1 1\n1 1.04\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/small.patt" "2.5e-4 0\n0 2.5e-4\n1.1\n1\n2 0\n0 1\n")
    add_spot_test(long_vectors "${build}/long.patt" "0, 1/2" "1 labels")
    add_spot_test(no_domain "${build}/clean.patt" "1,0" "1 labels")
    add_gui_test(patt_flat_matrix patt-gui "Commensurate:  false.* 1 labels" "${build}/flat.patt" "GUI_TEST_LABEL=1,0")
    add_spot_test(small_unit "${build}/small.patt" "1/2, 0" "1 labels")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/parallel.patt" "1 2\n2 4\n1.1\n1\n2 0\n0 1\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/far.patt" "1e200 0\n0 1e200\n1.1\n1\n2 0\n0 1\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/singular.patt" "1 0\n0 1\n1.1\n1\n1 2\n2 4\n")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/huge.patt" "1 0\n0 1\n1.1\n1\n2000 0\n0 2000\n")
    string(REPEAT "# a long file\n" 80000 comments)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/comments.patt" "${pattern}2 0\n0 1\nR90\n${comments}")
    add_gui_test(patt_parallel patt-gui "vectors are parallel.* 0 items" "${build}/parallel.patt")
    add_gui_test(patt_far patt-gui "vectors are parallel, or not usable.* 0 items" "${build}/far.patt")
    add_gui_test(patt_singular patt-gui "no valid domain number 1 of 1.* 0 items" "${build}/singular.patt")
    add_gui_test(patt_huge patt-gui "superstructure is too large.* 0 items" "${build}/huge.patt")
    add_gui_test(patt_long_file patt-gui "the file is too large.* 0 items" "${build}/comments.patt")
    add_gui_test(patt_empty_file patt-gui "no lattice vectors.* 0 items" "${own}/empty.patt")
    add_gui_test(patt_incomplete_file patt-gui "no valid domain number 2 of 2.* 0 items" "${own}/incomplete.patt")

    foreach(ending bmp png jpg svg pdf)
        set(picture "${pictures}/r3.${ending}")
        add_gui_test(patt_save_${ending} patt-gui "r3.${ending}: (complete|[0-9]+ x [0-9]+) with a drawing.*Saved \"r3.${ending}\""
            "${open}/fcc111.r3.patt|click actionSave|picture ${picture}" "GUI_TEST_FILE=${picture}")
    endforeach()
    add_gui_test(patt_save_again patt-gui "already exists.*again.png: [0-9]+ x [0-9]+ with a drawing"
        "${open}/fcc111.r3.patt|click actionSave|click actionSave|picture ${pictures}/again.png"
        "GUI_TEST_FILE=${pictures}/again.png")
    add_gui_test(patt_save_name_only patt-gui "name only.png: [0-9]+ x [0-9]+ with a drawing"
        "${open}/fcc111.r3.patt|click actionSave|picture ${pictures}/name only.png" "GUI_TEST_FILE=${pictures}/name only")
    add_gui_test(patt_copy patt-gui "clipboard: [0-9]+ x [0-9]+ with a drawing"
        "${open}/fcc111.r3.patt|click actionCopy|clipboard")
    # a full disk
    foreach(ending png svg pdf)
        add_test(NAME gui.patt_full_disk_${ending} COMMAND sh -c
            "echo old picture > \"$PICTURE\"; trap '' XFSZ; ulimit -f 8; ${preload}='$<TARGET_FILE:gui_window_test>' '$<TARGET_FILE:patt-gui>'; cat \"$PICTURE\"")
        set_tests_properties(gui.patt_full_disk_${ending} PROPERTIES
            PASS_REGULAR_EXPRESSION "message 'Cannot write.*old picture" FAIL_REGULAR_EXPRESSION "test failed;Saved" TIMEOUT 60
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;PICTURE=${pictures}/full.${ending};${open}/fcc111.r3.patt|savePicture ${pictures}/full.${ending}")
    endforeach()
    add_gui_test(patt_save_nowhere patt-gui "message 'Cannot write"
        "${open}/fcc111.r3.patt|savePicture ${pictures}/no/folder/r3.svg")
    add_gui_test(patt_save_unknown patt-gui "message 'Cannot write"
        "${open}/fcc111.r3.patt|savePicture ${pictures}/unknown.xyz")

    # the lattice: the same atoms as from the program latt
    add_gui_test(latt latt-gui "window 'Lattice GUI'")
    function(add_gui_latt_test name fields arguments message)
        add_test(NAME gui.latt_${name} COMMAND ${CMAKE_COMMAND}
            -DGUI=$<TARGET_FILE:latt-gui> -DLATT=$<TARGET_FILE:latt> -DTEST_LIBRARY=$<TARGET_FILE:gui_window_test>
            -DPRELOAD=${preload} -DNAME=${name} "-DFIELDS=${fields}" "-DLATT_ARGUMENTS=${arguments}" "-DMESSAGE=${message}"
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/run_gui_latt.cmake)
        set_tests_properties(gui.latt_${name} PROPERTIES TIMEOUT 60)
    endfunction()
    set(bulk ${PROJECT_SOURCE_DIR}/examples/models/nicu/Ni111_Cu.bul)
    add_gui_latt_test(cubic
        "lineModel=Fe|dblspin_h=2|dblspin_k=-1|dblspin_l=1|doubleSpinBox_a=2.87|comboPacking=bcc"
        "-h|2|-k|-1|-l|1|-a|2.87|-t|bcc|-n|Fe" "")
    set(high_index "lineModel=Ni|dblspin_h=7|dblspin_k=7|dblspin_l=2|doubleSpinBox_a=3.52")
    add_gui_latt_test(high_index "${high_index}|checkBox_d=on|doubleSpinBox_d=40"
        "-h|7|-k|7|-l|2|-a|3.52|-t|fcc|-n|Ni|-d|40" "")
    add_gui_latt_test(high_index_no_limit "${high_index}" "" "latt could not calculate this lattice.*larger displacement")
    # "#" is no script, and must not add a line
    add_gui_latt_test(hexagonal
        "lineModel=Co|dblspin_h=0|dblspin_k=0|dblspin_l=1|doubleSpinBox_a=2.51|doubleSpinBox_c=4.07|comboPacking=hcp|checkBox_Advanced=on"
        "-h|0|-k|0|-l|1|-a|2.51|-c|4.07|-t|hcp|-n|Co" "")
    add_gui_latt_test(input "checkBox_UseInputFile=on|lineInput=${bulk}" "-i|${bulk}" "")
    add_gui_latt_test(zero "dblspin_l=0|doubleSpinBox_a=3.52" "" "latt could not calculate this lattice.*Miller indices are zero")
    add_gui_latt_test(no_constant "dblspin_l=1" "" "latt could not calculate this lattice.*'0' is not a valid number for -a")
    add_gui_latt_test(same_file "checkBox_UseInputFile=on|lineInput=@DIR@/gui.xyz" "" "The output would replace the input file")
    add_gui_latt_test(same_inf_file "checkBox_UseInputFile=on|lineInput=@DIR@/gui.xyz.inf" "" "The output would replace the input file")
    add_gui_latt_test(inf_is_a_folder "lineModel=Fe|dblspin_h=2|dblspin_k=-1|dblspin_l=1|doubleSpinBox_a=2.87|comboPacking=bcc" "" "The atoms could not be written")
    # a program latt which crashes after it has written files, and one which does not end
    foreach(kind crashes waits)
        set(program "${CMAKE_CURRENT_BINARY_DIR}/latt ${kind}/latt")
        file(WRITE "${program}" "#!/bin/sh\nfor output; do :; done\necho atoms | tee \"$output\" > \"$output.inf\"\n")
        file(CHMOD "${program}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    endforeach()
    file(APPEND "${CMAKE_CURRENT_BINARY_DIR}/latt crashes/latt" "kill -9 $$\n")
    file(APPEND "${CMAKE_CURRENT_BINARY_DIR}/latt waits/latt" "echo $$ >> \"\${0%/*}/started\"\nexec sleep 50\n")
    add_gui_test(latt_crashes latt-gui "message 'latt could not calculate this lattice"
        "PATH=${CMAKE_CURRENT_BINARY_DIR}/latt crashes:/usr/bin:/bin" "GUI_TEST_CALL=click btn_Generate"
        "GUI_TEST_SET=lineOutput=${pictures}/crash.xyz")
    # a second click has no effect, and latt ends with the window
    add_test(NAME gui.latt_waits COMMAND sh -c
        "rm -f started; ${preload}='$<TARGET_FILE:gui_window_test>' '$<TARGET_FILE:latt-gui>'; echo starts: $(wc -l < started); kill -0 $(cat started) || echo latt has ended")
    set_tests_properties(gui.latt_waits PROPERTIES TIMEOUT 40 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/latt waits"
        PASS_REGULAR_EXPRESSION "starts: 1.*latt has ended" FAIL_REGULAR_EXPRESSION "test failed"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;PATH=${CMAKE_CURRENT_BINARY_DIR}/latt waits:/usr/bin:/bin;GUI_TEST_SET=lineOutput=${pictures}/wait.xyz;GUI_TEST_CALL=impatient btn_Generate|click btn_Generate")
    add_gui_test(latt_no_output latt-gui "message 'Please choose an output file" "GUI_TEST_CALL=click btn_Generate")

    # The program latt is not found, and chosen in a dialog. This one does nothing at all.
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/latt does nothing" "#!/bin/sh\nexit 0\n")
    file(CHMOD "${CMAKE_CURRENT_BINARY_DIR}/latt does nothing" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
    add_gui_test(latt_choose latt-gui
        "message 'The atoms could not be written.*setting EXTERNAL_PATHS/lattExePath '${CMAKE_CURRENT_BINARY_DIR}/latt does nothing'"
        "PATH=/nowhere" "GUI_TEST_FILE=${CMAKE_CURRENT_BINARY_DIR}/latt does nothing"
        "GUI_TEST_SET=lineOutput=${pictures}/none.xyz" "GUI_TEST_CALL=click btn_Generate|setting EXTERNAL_PATHS/lattExePath")
endif()
