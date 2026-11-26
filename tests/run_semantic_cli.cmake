foreach(command IN ITEMS check symbols typed-ast)
    execute_process(
        COMMAND "${PROGRAM}" "${command}" "${SOURCE_DIR}/examples/semantic-valid.bd1"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
    )
    if(NOT status EQUAL 2 OR NOT output MATCHES "validacao semantica completa: pendente"
       OR NOT errors MATCHES "P001" OR NOT errors MATCHES "P002")
        message(FATAL_ERROR "${command}: status=${status}\n${output}\n${errors}")
    endif()
    if(command STREQUAL "symbols" AND NOT output MATCHES "steps \\| int \\| 0")
        message(FATAL_ERROR "tabela de simbolos ausente")
    endif()
    if(command STREQUAL "typed-ast" AND NOT output MATCHES "tipo=bool simbolo=")
        message(FATAL_ERROR "AST anotada ausente")
    endif()
endforeach()

execute_process(
    COMMAND "${PROGRAM}" check "${SOURCE_DIR}/examples/round-trip.bd1"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
)
if(NOT status EQUAL 2 OR errors MATCHES "erro semantico")
    message(FATAL_ERROR "percurso ida e volta: status=${status}\n${output}\n${errors}")
endif()

execute_process(
    COMMAND "${PROGRAM}" check "${SOURCE_DIR}/examples/semantic-errors.bd1"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
)
if(NOT status EQUAL 1 OR NOT errors MATCHES "E001" OR NOT errors MATCHES "E002"
   OR NOT errors MATCHES "E003" OR NOT errors MATCHES "E004" OR NOT errors MATCHES "E005")
    message(FATAL_ERROR "erros semanticos: status=${status}\n${output}\n${errors}")
endif()

foreach(input IN ITEMS lexical-errors syntax-errors)
    execute_process(
        COMMAND "${PROGRAM}" check "${SOURCE_DIR}/examples/${input}.bd1"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors
    )
    if(NOT status EQUAL 1 OR errors MATCHES "P001|P002|erro semantico")
        message(FATAL_ERROR "etapas anteriores devem bloquear semantica: ${input}\n${errors}")
    endif()
endforeach()
