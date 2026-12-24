# The input formats to the expected file, and the expected file stays as it is.
foreach(source ${INPUT} ${EXPECTED})
  execute_process(COMMAND ${TOOL} ${source} ${OUTPUT} ${FLAGS} COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${OUTPUT} ${EXPECTED} RESULT_VARIABLE differs)
  if(differs)
    file(READ ${OUTPUT} actual)
    message(FATAL_ERROR "formatting ${source} does not give ${EXPECTED}:\n${actual}")
  endif()
endforeach()
