# A program under the simulator prints exactly what the file WANT holds.
execute_process(COMMAND ${SIM} ${ELF} OUTPUT_FILE ${GOT} RESULT_VARIABLE failed)
if(failed)
    message(FATAL_ERROR "${ELF}: ${failed}")
endif()
execute_process(COMMAND diff -u ${WANT} ${GOT} RESULT_VARIABLE differs)
if(differs)
    message(FATAL_ERROR "not as in ${WANT}")
endif()
