function(expect_errors expected)
  execute_process(COMMAND ${NICKEL} test/modules/excerpts/main.nl ${ARGN} WORKING_DIRECTORY ${SRC}
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err ENCODING UTF-8)
  string(REPLACE "\r\n" "\n" actual "${out}${err}")
  file(READ ${SRC}/test/modules/excerpts/${expected} wanted)
  string(REPLACE "\r\n" "\n" wanted "${wanted}")
  if(NOT code EQUAL 1 OR NOT actual STREQUAL wanted)
    message(FATAL_ERROR "exit code ${code}; output differs from ${expected}:\n${actual}")
  endif()
endfunction()

expect_errors(excerpts.expected)
expect_errors(plain.expected --check --plain-diagnostics)
