# Users ask questions and report errors on the issue page. The programs, the manual and the
# files for packages name this page and no e-mail address. Addresses of authors may stay.
#
# Variables: PROGRAMS (list), SOURCE
cmake_minimum_required(VERSION 3.16)

set(page "https://github.com/Liam-Deacon/CLEED/issues")
set(address "[A-Za-z0-9._-]+@[A-Za-z0-9-]+[.][A-Za-z.]+")

foreach(program IN LISTS PROGRAMS)
    execute_process(COMMAND "${program}" -V RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${out}" "${page}" position)
    if(NOT code EQUAL 0 OR position EQUAL -1 OR "${out}${err}" MATCHES "${address}")
        message(SEND_ERROR "${program} -V (${code}) does not name ${page}: ${out}${err}")
    endif()
endforeach()

file(GLOB_RECURSE files "${SOURCE}/doc/*.rst" "${SOURCE}/doc/*.md")
file(GLOB pages "${SOURCE}/man/*.1" "${SOURCE}/man/*.rst")
file(GLOB scripts "${SOURCE}/src/scripts/*.sh" "${SOURCE}/src/scripts/*.py")
list(APPEND scripts "${SOURCE}/src/cleed-gui/src/gui/PeriodicTable.py")
foreach(file IN LISTS files pages scripts ITEMS "${SOURCE}/Readme.md" "${SOURCE}/CMakeLists.txt" "${SOURCE}/configure.ac")
    file(READ "${file}" text)
    string(REGEX MATCH "([Mm]ail|EMAIL|[Rr]eport|[Ss]end|[Cc]ontact|CONTACT|[Ff]ixes|AC_INIT)[^\n]*\n?[^\n]*${address}" found "${text}")
    if(found)
        message(SEND_ERROR "${file}: ${found}")
    endif()
endforeach()
list(LENGTH files number)
if(number LESS 20)
    message(FATAL_ERROR "only ${number} pages of the manual were found")
endif()
