# A whole session with `nickel lsp`: every message is written to one file and fed to the server, then the replies
# are looked up in its output.
set(dir "${BIN}/cli_lsp test/кирилиця")
set(session ${BIN}/cli_lsp_session)
file(REMOVE_RECURSE ${BIN}/cli_lsp\ test)
# The root keeps the .editorconfig files of the repository out.
file(WRITE "${dir}/.editorconfig" "root = true\n")
# On disk the library lacks `twice`; only the unsaved buffer of the editor has it.
file(WRITE "${dir}/lib.nl" "export func once(int x) -> int { return x; }\n")

function(send body)
  string(LENGTH "${body}" length)
  # Written in text mode, so a line ends in CR LF on Windows; the server takes both.
  file(APPEND ${session} "Content-Length: ${length}\n\n${body}")
endfunction()

function(quote out text)
  string(REPLACE "\\" "\\\\" text "${text}")
  string(REPLACE "\"" "\\\"" text "${text}")
  string(REPLACE "\n" "\\n" text "${text}")
  set(${out} "\"${text}\"" PARENT_SCOPE)
endfunction()

function(open uri text)
  quote(quoted "${text}")
  send("{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":{\"textDocument\":{\"uri\":\"${uri}\",\"text\":${quoted}}}}")
endfunction()

function(edit uri text)
  quote(quoted "${text}")
  send("{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\",\"params\":{\"textDocument\":{\"uri\":\"${uri}\"},\"contentChanges\":[{\"text\":${quoted}}]}}")
endfunction()

function(ask id method uri line character)
  send("{\"jsonrpc\":\"2.0\",\"id\":${id},\"method\":\"textDocument/${method}\",\"params\":{\"textDocument\":{\"uri\":\"${uri}\"},\"position\":{\"line\":${line},\"character\":${character}}}}")
endfunction()

# The path as an editor writes it: percent-encoded.
string(REPLACE " " "%20" base "${BIN}/cli_lsp test")
string(REPLACE ":" "%3A" base "${base}")
if(NOT base MATCHES "^/")
  set(base "/${base}")
endif()
set(folder "file://${base}/%D0%BA%D0%B8%D1%80%D0%B8%D0%BB%D0%B8%D1%86%D1%8F")
set(main ${folder}/main.nl)
set(lib ${folder}/lib.nl)

set(program "import { twice } from \"./lib.nl\";\nstring s = \"привіт 😀\"; int n = twice(2); print(n);\n")
set(unfinished "${program}print(\n")

file(REMOVE ${session})
send("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}")
send("{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}")
open(${main} "${program}")
open(${lib} "export func twice(int x) -> int { return x * 2; }\n")
# After a string with Cyrillic and a character outside the basic plane, where UTF-16 columns differ from bytes.
ask(2 hover ${main} 1 33)
ask(3 definition ${main} 1 33)
edit(${main} "${unfinished}")
ask(4 hover ${main} 1 33)
edit(${main} "int wrong = \"text\";\n")
edit(${main} "int  wrong=1;\n")
send("{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"textDocument/formatting\",\"params\":{\"textDocument\":{\"uri\":\"${main}\"}}}")
ask(6 hover ${main} 40 0)
send("{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"textDocument/unknown\",\"params\":{}}")
send("this is not JSON")
# The error of an imported file is shown on the import that brings it in, here the second one.
file(WRITE "${dir}/broken.nl" "export func f( {\n")
open(${folder}/other.nl "import { sqrt } from \"std/math\";\nimport { f } from \"./broken.nl\";\n")
send("{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"shutdown\"}")
send("{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}")

execute_process(COMMAND ${NICKEL} lsp --stdio INPUT_FILE ${session} RESULT_VARIABLE code OUTPUT_VARIABLE out
  ERROR_VARIABLE err TIMEOUT 60)
if(NOT code EQUAL 0)
  message(FATAL_ERROR "exit code ${code}: ${err}\n${out}")
endif()

set(rest "${out}")
function(expect text)
  string(FIND "${rest}" "${text}" at)
  if(at EQUAL -1)
    message(FATAL_ERROR "expected, in this order:\n${text}\nin:\n${out}")
  endif()
  string(LENGTH "${text}" length)
  math(EXPR after "${at} + ${length}")
  string(SUBSTRING "${rest}" ${after} -1 rest)
  set(rest "${rest}" PARENT_SCOPE)
endfunction()

set(clean "\"uri\":\"${main}\",\"diagnostics\":[]")
expect("\"definitionProvider\":true")
# Alone, the main file sees the library on disk, which has no `twice`.
expect("does not export 'twice'")
# The buffer of the library replaces it.
expect("${clean}")
expect("\"id\":2,\"result\":{\"contents\":{\"kind\":\"markdown\",\"value\":\"```nl\\nfunc twice(int x) -> int\\n```\"},\"range\":{\"start\":{\"line\":1,\"character\":32},\"end\":{\"line\":1,\"character\":37}}}")
expect("\"id\":3,\"result\":{\"uri\":\"${lib}\",\"range\":{\"start\":{\"line\":0,\"character\":12}")
expect("\"severity\":1")
# The last good reading still answers while a line is unfinished.
expect("\"id\":4,\"result\":{\"contents\"")
expect("cannot assign 'string' to 'wrong' of type 'int'")
expect("${clean}")
expect("\"newText\":\"int wrong = 1;\\n\"")
expect("\"id\":6,\"result\":null")
expect("\"id\":7,\"error\":{\"code\":-32601")
expect("other.nl\",\"diagnostics\":[{\"range\":{\"start\":{\"line\":1,\"character\":0}")
expect("\"id\":8,\"result\":null")
