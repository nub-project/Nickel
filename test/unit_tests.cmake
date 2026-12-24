execute_process(COMMAND ${NICKEL} test ${LEVEL} test/unit WORKING_DIRECTORY ${SRC} RESULT_VARIABLE code
  OUTPUT_VARIABLE out ERROR_VARIABLE err)
# The leading digit keeps "10 failed" and an empty run of "0 passed" from passing.
if(NOT code EQUAL 0 OR NOT out MATCHES "\n[1-9][0-9]* passed, 0 failed")
  message(FATAL_ERROR "nickel test test/unit: exit code ${code}: ${out}${err}")
endif()
