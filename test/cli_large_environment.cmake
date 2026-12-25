# The environment takes stack space, which must not turn the "stack overflow" error into a crash.
string(REPEAT "a" 100000 big)
foreach(name A B C D E F)
  set(ENV{NL_BIG_${name}} ${big})
endforeach()
execute_process(COMMAND ${NICKEL} test/run/stack_overflow.nl WORKING_DIRECTORY ${SRC}
  OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE result)
file(READ ${SRC}/test/run/stack_overflow.expected expected)
if(NOT "${out}${err}" STREQUAL expected)
  message(FATAL_ERROR "exit ${result}, output differs:\n${out}${err}")
endif()
