# PROGRAM FLAG must exit with an error message. A crash is reported by
# execute_process as text instead of a number.
execute_process(COMMAND "${PROGRAM}" ${FLAG}
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 20)
if(MESSAGE_ON_STDOUT)
    string(APPEND err "${out}")
endif()
if(NOT code MATCHES "^-?[0-9]+$" OR code EQUAL 0 OR NOT err MATCHES "error"
   OR err MATCHES "AddressSanitizer")
    message(FATAL_ERROR "${PROGRAM} ${FLAG}: result '${code}': ${err}")
endif()
