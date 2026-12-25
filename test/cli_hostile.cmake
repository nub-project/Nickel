# Source files and folders that somebody else wrote.
set(work "${BIN}/cli_hostile_test")
file(REMOVE_RECURSE "${work}")
file(MAKE_DIRECTORY "${work}")

function(nickel expected)
  execute_process(COMMAND ${NICKEL} ${ARGN} WORKING_DIRECTORY "${work}"
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT code EQUAL expected)
    message(FATAL_ERROR "nickel ${ARGN} exited with ${code} instead of ${expected}: ${out}${err}")
  endif()
  set(out "${out}${err}" PARENT_SCOPE)
endfunction()

function(expect text)
  string(FIND "${out}" "${text}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "expected '${text}' in: ${out}")
  endif()
endfunction()

# Diagnostics quote the source line, so an import must not reach files that are not source.
file(WRITE "${work}/secret.txt" "hunter2 'token\n")
file(WRITE "${work}/reads.nl" "import { a } from \"./secret.txt\";\n")
nickel(1 reads.nl --check)
expect("only .nl files can be imported")
if(out MATCHES "hunter2")
  message(FATAL_ERROR "the imported file was shown: ${out}")
endif()
if(NOT WIN32)
  file(CREATE_LINK secret.txt "${work}/link.nl" SYMBOLIC)
  file(WRITE "${work}/links.nl" "import { a } from \"./link.nl\";\n")
  nickel(1 links.nl --check)
  expect("only .nl files can be imported")
  if(out MATCHES "hunter2")
    message(FATAL_ERROR "the linked file was shown: ${out}")
  endif()
endif()

file(MAKE_DIRECTORY "${work}/dir.nl")
nickel(1 dir.nl --check)
expect("Cannot open dir.nl")

# The loader recurses once per file of a chain.
foreach(i RANGE 0 599)
  math(EXPR next "${i} + 1")
  file(WRITE "${work}/m${i}.nl" "import { f } from \"./m${next}.nl\";\n")
endforeach()
file(WRITE "${work}/m600.nl" "export func f() { }\n")
nickel(1 m0.nl --check)
expect("imports are nested too deeply")

# Control characters would let a file rewrite the terminal that shows its errors.
string(ASCII 27 escape)
file(WRITE "${work}/escape.nl" "import { a } from \"./${escape}[2J.nl\"; // ${escape}]0;title\n")
nickel(1 escape.nl --check)
expect("cannot open './?[2J.nl'")
expect("// ?]0;title")
if(out MATCHES "${escape}")
  message(FATAL_ERROR "a control character reached the output")
endif()

# The same for the two-byte controls, and for a name that only reaches a usage error.
string(ASCII 194 155 csi)
file(WRITE "${work}/csi.nl" "'' // ${csi}2J\n")
nickel(1 csi.nl --check)
expect("// ?2J")
file(WRITE "${work}/csi.nl" "import { a } from \"./${csi}2J.nl\";\n")
nickel(1 csi.nl --check)
expect("cannot open './?2J.nl'")
nickel(2 format "${escape}[2J")
expect("no such file or folder ?[2J")

# Every error quotes its line, so their number is limited.
string(REPEAT "@" 3000 bad)
file(WRITE "${work}/bad.nl" "${bad}\n")
nickel(1 bad.nl --check)
expect("... and 2900 more errors")

# A link in a folder must not make format rewrite a file outside it.
if(NOT WIN32)
  file(MAKE_DIRECTORY "${work}/folder")
  file(WRITE "${work}/outside.nl" "print( 1 );\n")
  file(CREATE_LINK ../outside.nl "${work}/folder/link.nl" SYMBOLIC)
  file(CREATE_LINK loop.nl "${work}/folder/loop.nl" SYMBOLIC)
  nickel(0 format folder)
  file(READ "${work}/outside.nl" outside)
  if(NOT outside STREQUAL "print( 1 );\n")
    message(FATAL_ERROR "format rewrote a file through a link: ${outside}")
  endif()

  # A file name is as untrusted as the file.
  file(MAKE_DIRECTORY "${work}/names")
  file(WRITE "${work}/names/${escape}[2J.nl" "print( 1 );\n")
  nickel(1 format --check names)
  expect("names/?[2J.nl")
endif()
