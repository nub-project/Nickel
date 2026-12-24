function(run expected_code)
  execute_process(COMMAND ${NICKEL} test ${ARGN} WORKING_DIRECTORY ${SRC}/test/runner RESULT_VARIABLE code
    OUTPUT_VARIABLE out ERROR_VARIABLE err)
  string(REPLACE "\r\n" "\n" out "${out}")
  if(NOT code EQUAL expected_code)
    message(FATAL_ERROR "test ${ARGN}: exit code ${code}, expected ${expected_code}: ${out}${err}")
  endif()
  set(out "${out}" PARENT_SCOPE)
  set(err "${err}" PARENT_SCOPE)
endfunction()

function(expect expected)
  if(NOT out STREQUAL expected)
    message(FATAL_ERROR "printed:\n${out}\nexpected:\n${expected}")
  endif()
endfunction()

set(math "inside a test
PASS adds numbers
FAIL wrong sum: expected 3 but got 2
FAIL runtime error: index 0 out of range for length 0
FAIL thrown string: plain text
FAIL thrown object with a message: it broke
FAIL thrown object with toString: described
FAIL thrown object without either: uncaught Silent
PASS runs after failures
")

run(1 suite)
expect("${math}PASS joins strings\n3 passed, 6 failed\n")
run(0 suite/nested/strings.test.nl)
expect("PASS joins strings\n1 passed, 0 failed\n")
run(1 suite/math.test.nl)
expect("${math}2 passed, 6 failed\n")
run(0 --filter strings suite)
expect("PASS joins strings\n1 passed, 0 failed\n")
run(1 suite --filter "wrong")
expect("FAIL wrong sum: expected 3 but got 2\n0 passed, 1 failed\n")

run(1 broken/exit.test.nl)
expect("PASS before\nFAIL leaves the program: the program ended before the test finished\n1 passed, 1 failed\n")
run(1 broken/type.test.nl suite/nested)
expect("FAIL broken/type.test.nl: does not compile\nPASS joins strings\n1 passed, 1 failed\n")
if(NOT err MATCHES "broken/type.test.nl:2:[0-9]+: error:")
  message(FATAL_ERROR "the compile error was not reported: ${err}")
endif()

foreach(bad "missing" "missing.test.nl" "suite/math.nl" "--filter" "--unknown")
  run(2 ${bad})
  expect("")
endforeach()
