set(exe ${BIN}/cli_program_args_test${CMAKE_EXECUTABLE_SUFFIX})
file(REMOVE ${exe})

function(check expected_code expected_output)
  execute_process(COMMAND ${ARGN} WORKING_DIRECTORY ${SRC} RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
    ENCODING UTF-8)
  string(REPLACE "\r\n" "\n" actual "${out}${err}")
  if(NOT code STREQUAL expected_code OR NOT actual STREQUAL expected_output)
    message(FATAL_ERROR "${ARGN}\nexit code ${code}, expected ${expected_code}; output:\n${actual}")
  endif()
endfunction()

check(0 "" ${NICKEL} test/cli_args.nl -o ${exe})

# Each of these breaks some naive way of quoting a command line.
# CMake source rather than a list: a list drops the empty argument and lets a trailing backslash escape a separator.
set(command [=[a "b c" "" "q\"uote" "back\\" "a\\\"b" "%PATH%" "$HOME" "it's" "x&y^z|w" --help -o -- "привіт"]=])
set(expected "[a]\n[b c]\n[]\n[q\"uote]\n[back\\]\n[a\\\"b]\n[%PATH%]\n[$HOME]\n[it's]\n[x&y^z|w]\n[--help]\n[-o]\n[--]\n[привіт]\n")
foreach(program "[==[${NICKEL}]==] test/cli_args.nl --" "[==[${exe}]==]")
  cmake_language(EVAL CODE "execute_process(COMMAND ${program} ${command} WORKING_DIRECTORY [==[${SRC}]==]
    RESULT_VARIABLE code OUTPUT_VARIABLE out ENCODING UTF-8)")
  string(REPLACE "\r\n" "\n" out "${out}")
  if(NOT code EQUAL 3 OR NOT out STREQUAL expected)
    message(FATAL_ERROR "${program}: exit code ${code}; output:\n${out}")
  endif()
endforeach()

check(0 "" ${NICKEL} test/cli_args.nl)
check(0 "" ${NICKEL} test/cli_args.nl --)
check(1 "before error\nruntime error: index 0 out of range for length 0\n" ${NICKEL} test/cli_args.nl -- fail)

if(NOT WIN32)
  string(ASCII 255 invalid)
  string(ASCII 239 191 189 replacement)
  check(3 "[a${replacement}]\n" ${NICKEL} test/cli_args.nl -- "a${invalid}")
  check(0 "empty variable: ''\n" ${CMAKE_COMMAND} -E env NL_OS_EMPTY= ${exe})
endif()

check(2 "nickel: -- cannot be used with another option; try nickel --help\n" ${NICKEL} test/cli_args.nl --check -- a)
check(2 "nickel: -- must come after the input file; try nickel --help\n" ${NICKEL} -- test/cli_args.nl)
file(REMOVE ${exe})
