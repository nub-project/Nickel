cmake_minimum_required(VERSION 3.20)

file(STRINGS VERSION NICKEL_VERSION LIMIT_COUNT 1)
project(Nickel VERSION ${NICKEL_VERSION} LANGUAGES C CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION runtime/rt.c)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The C runtime is compiled into the compiler binary, so a release is a single file.
file(READ runtime/rt.c NICKEL_RUNTIME_SOURCE)
file(WRITE ${CMAKE_BINARY_DIR}/generated/runtime_source.inc "R\"NLRT(${NICKEL_RUNTIME_SOURCE})NLRT\"")

add_executable(nickel src/main.cpp src/lexer.cpp src/ast.cpp src/parser.cpp src/sema.cpp src/monomorph.cpp src/codegen.cpp
  src/toolchain.cpp src/loader.cpp src/format.cpp src/editorconfig.cpp)
# The standard library (lib/*.nl) is embedded the same way, one entry per module, imported as "std/<name>".
file(GLOB NICKEL_STD_FILES CONFIGURE_DEPENDS lib/*.nl)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NICKEL_STD_FILES})
set(NICKEL_STD_ENTRIES "")
foreach(std_file ${NICKEL_STD_FILES})
  get_filename_component(std_name ${std_file} NAME_WE)
  file(READ ${std_file} std_text)
  string(APPEND NICKEL_STD_ENTRIES "{\"std/${std_name}\", R\"NLSTD(${std_text})NLSTD\"},\n")
endforeach()
file(WRITE ${CMAKE_BINARY_DIR}/generated/std_sources.inc "${NICKEL_STD_ENTRIES}")

# The core library (lib/core/*.nl) is loaded before every program and its names need no import.
file(GLOB NICKEL_CORE_FILES CONFIGURE_DEPENDS lib/core/*.nl)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${NICKEL_CORE_FILES})
# Sema sees only the core files loaded earlier, and the others bound their type parameters by these interfaces.
list(FILTER NICKEL_CORE_FILES EXCLUDE REGEX "/interfaces\\.nl$")
list(PREPEND NICKEL_CORE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/lib/core/interfaces.nl)
set(NICKEL_CORE_ENTRIES "")
foreach(core_file ${NICKEL_CORE_FILES})
  get_filename_component(core_name ${core_file} NAME_WE)
  file(READ ${core_file} core_text)
  string(APPEND NICKEL_CORE_ENTRIES "{\"core/${core_name}\", R\"NLSTD(${core_text})NLSTD\"},\n")
endforeach()
file(WRITE ${CMAKE_BINARY_DIR}/generated/core_sources.inc "${NICKEL_CORE_ENTRIES}")

target_include_directories(nickel PRIVATE ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(nickel PRIVATE NICKEL_VERSION="${PROJECT_VERSION}")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(nickel PRIVATE -Wall -Wextra)
endif()
# Ship binaries that do not depend on a libstdc++ DLL or .so found on the user's machine.
if(WIN32)
  # Code nested up to the parser's limit needs as much stack as Linux gives by default.
  set(NICKEL_STACK -Wl,--stack,8388608)
  target_link_options(nickel PRIVATE -static ${NICKEL_STACK})
elseif(UNIX AND NOT APPLE)
  target_link_options(nickel PRIVATE -static-libstdc++ -static-libgcc)
endif()

add_executable(format_tool test/format/format_tool.cpp src/editorconfig.cpp src/format.cpp src/lexer.cpp)
target_include_directories(format_tool PRIVATE src)
if(WIN32)
  target_link_options(format_tool PRIVATE -static)
endif()

enable_testing()

function(add_golden_test name input flag expected)
  add_test(NAME ${name}
    COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DINPUT=${input} -DFLAG=${flag}
      -DEXPECTED=${expected} -DSTDIN=${ARGN} -DSRC=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/test/run_golden.cmake)
endfunction()

add_test(NAME version COMMAND nickel --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "^nickel ${PROJECT_VERSION}")

add_test(NAME cli_help COMMAND nickel --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "^Usage: nickel" FAIL_REGULAR_EXPRESSION "dump")
add_test(NAME cli_version_short COMMAND nickel -V)
set_tests_properties(cli_version_short PROPERTIES PASS_REGULAR_EXPRESSION "^nickel ${PROJECT_VERSION}")
add_test(NAME cli_usage_error
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -P ${CMAKE_SOURCE_DIR}/test/cli_usage_error.cmake)
add_test(NAME cli_excerpts
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_excerpts.cmake)
add_test(NAME cli_format
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_format.cmake)
add_test(NAME cli_test_runner
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_test_runner.cmake)
add_test(NAME cli_test_runner_empty
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_test_runner_empty.cmake)
add_test(NAME run_unit_tests
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/unit_tests.cmake)
add_test(NAME stress_unit_tests
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/unit_tests.cmake)
set_tests_properties(stress_unit_tests PROPERTIES ENVIRONMENT NL_GC_STRESS=1)
add_golden_test(run_test_blocks_ignored test/modules/test_ignored/main.nl "" test/modules/test_ignored/run.expected)
add_test(NAME format_roundtrip
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/format_roundtrip.cmake)
add_test(NAME cli_build_output
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_build_output.cmake)

# Windows keeps the environment outside the stack and limits a variable to 32767 characters.
if(NOT WIN32)
  add_test(NAME cli_large_environment
    COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR}
      -P ${CMAKE_SOURCE_DIR}/test/cli_large_environment.cmake)
endif()

add_test(NAME cli_temporary
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_temporary.cmake)
add_test(NAME cli_hostile
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DBIN=${CMAKE_BINARY_DIR} -P ${CMAKE_SOURCE_DIR}/test/cli_hostile.cmake)
add_golden_test(ast_test_blocks test/modules/test_blocks/valid.test.nl --dump-ast test/modules/test_blocks/valid.ast)
add_golden_test(check_test_blocks test/modules/test_blocks/valid.test.nl --check test/modules/test_blocks/valid.check)
add_golden_test(check_test_blocks_plain_names test/modules/test_blocks/plain_names.nl --check test/modules/test_blocks/plain_names.check)
add_golden_test(check_test_blocks_ordinary_file test/modules/test_blocks/ordinary.nl --check test/modules/test_blocks/ordinary_file.check)
add_golden_test(check_test_blocks_imported_file test/modules/test_blocks/ordinary_import.nl --check test/modules/test_blocks/imported_file.check)
add_golden_test(check_test_blocks_duplicate test/modules/test_blocks/duplicate.test.nl --check test/modules/test_blocks/duplicate.check)
add_golden_test(check_test_blocks_name test/modules/test_blocks/name.test.nl --check test/modules/test_blocks/name.check)
# Inputs that once crashed the compiler front end, found by tools/fuzz.
foreach(name deep_parens long_chain unknown_type_member import_bad_utf8 duplicate_declaration super_without_base)
  add_golden_test(check_fuzz_${name} test/fuzz/${name}.nl --check test/fuzz/${name}.check)
endforeach()

add_golden_test(check_test_blocks_body test/modules/test_blocks/body.test.nl --check test/modules/test_blocks/body.check)
add_golden_test(check_test_blocks_import test/modules/test_blocks/import.nl --check test/modules/test_blocks/import.check)
add_golden_test(check_test_blocks_run test/modules/test_blocks/valid.test.nl "" test/modules/test_blocks/run.check)

foreach(name mainTest subTest_1 subTest_2 subTest_3 subTest_4)
  add_golden_test(tokens_${name} test/${name}.nl --dump-tokens test/golden/${name}.tokens)
  add_golden_test(ast_${name} test/${name}.nl --dump-ast test/golden/${name}.ast)
  add_golden_test(check_${name} test/${name}.nl --check test/golden/${name}.check)
  set(stdin "")
  if(EXISTS ${CMAKE_SOURCE_DIR}/test/${name}.in)
    set(stdin test/${name}.in)
  endif()
  add_golden_test(run_${name} test/${name}.nl "" test/golden/${name}.out ${stdin})
endforeach()
add_golden_test(tokens_edge test/lexer/edge.nl --dump-tokens test/golden/edge.tokens)
add_golden_test(ast_prec test/parser/prec.nl --dump-ast test/golden/prec.ast)
add_golden_test(ast_decl test/parser/decl.nl --dump-ast test/golden/decl.ast)
add_golden_test(ast_errors test/parser/errors.nl --dump-ast test/golden/errors.ast)
add_golden_test(ast_generic_functions test/parser/generic_functions.nl --dump-ast test/golden/generic_functions.ast)
add_golden_test(ast_generic_functions_errors test/parser/generic_functions_errors.nl --dump-ast test/golden/generic_functions_errors.ast)
add_golden_test(ast_generic_types test/parser/generic_types.nl --dump-ast test/golden/generic_types.ast)
add_golden_test(ast_bounds test/parser/bounds.nl --dump-ast test/golden/bounds.ast)
add_golden_test(ast_generic_types_errors test/parser/generic_types_errors.nl --dump-ast test/golden/generic_types_errors.ast)
add_golden_test(ast_function_types test/parser/function_types.nl --dump-ast test/golden/function_types.ast)
add_golden_test(ast_function_types_errors test/parser/function_types_errors.nl --dump-ast test/golden/function_types_errors.ast)
add_golden_test(ast_function_calls test/parser/function_calls.nl --dump-ast test/golden/function_calls.ast)
add_golden_test(ast_lambdas test/parser/lambdas.nl --dump-ast test/golden/lambdas.ast)
add_golden_test(ast_lambdas_errors test/parser/lambdas_errors.nl --dump-ast test/golden/lambdas_errors.ast)
add_golden_test(check_function_types test/sema/function_types.nl --check test/golden/sema_function_types.check)
add_golden_test(check_function_types_errors test/sema/function_types_errors.nl --check test/golden/sema_function_types_errors.check)
add_golden_test(check_lambdas test/sema/lambdas.nl --check test/golden/sema_lambdas.check)
add_golden_test(check_lambdas_errors test/sema/lambdas_errors.nl --check test/golden/sema_lambdas_errors.check)
add_golden_test(check_invalid_utf8 test/sema/invalid_utf8.nl --check test/golden/sema_invalid_utf8.check)
add_golden_test(check_float_range test/sema/float_range.nl --check test/golden/sema_float_range.check)
add_golden_test(check_invalid_name test/sema/invalid_name.nl --check test/golden/sema_invalid_name.check)
add_golden_test(check_optional_target test/parser/optional_target.nl --check test/golden/parser_optional_target.check)
add_golden_test(run_core_names test/modules/core_names/main.nl "" test/modules/core_names/main.expected)
add_golden_test(check_ok test/sema/ok.nl --check test/golden/sema_ok.check)
add_golden_test(check_errors test/sema/errors.nl --check test/golden/sema_errors.check)
add_golden_test(run_features test/run/features.nl "" test/run/features.expected)
add_golden_test(run_names test/run/names.nl "" test/run/names.expected)
add_golden_test(run_badint test/run/badint.nl "" test/run/badint.expected)

add_golden_test(ast_loops test/run/loops.nl --dump-ast test/golden/loops.ast)
add_golden_test(run_loops test/run/loops.nl "" test/run/loops.expected)
add_golden_test(tokens_unicode_escapes test/lexer/unicode_escapes.nl --dump-tokens test/golden/unicode_escapes.tokens)
add_golden_test(tokens_template test/lexer/template.nl --dump-tokens test/golden/template.tokens)
add_golden_test(tokens_template_errors test/lexer/template_errors.nl --dump-tokens test/golden/template_errors.tokens)
add_golden_test(ast_template test/parser/template.nl --dump-ast test/golden/template.ast)
add_golden_test(run_strings test/run/strings.nl "" test/run/strings.expected)
add_golden_test(run_substring_error test/run/substring_error.nl "" test/run/substring_error.expected)
add_golden_test(ast_arrays test/parser/arrays.nl --dump-ast test/golden/arrays.ast)
add_golden_test(ast_array_errors test/parser/array_errors.nl --dump-ast test/golden/array_errors.ast)
add_golden_test(check_arrays test/sema/arrays.nl --check test/golden/sema_arrays.check)
add_golden_test(run_arrays test/run/arrays.nl "" test/run/arrays.expected)
add_golden_test(run_index_error test/run/index_error.nl "" test/run/index_error.expected)
add_golden_test(run_pop_error test/run/pop_error.nl "" test/run/pop_error.expected)
add_golden_test(check_methods test/sema/methods.nl --check test/golden/sema_methods.check)
add_golden_test(ast_try test/parser/try.nl --dump-ast test/golden/try.ast)
add_golden_test(ast_try_errors test/parser/try_errors.nl --dump-ast test/golden/try_errors.ast)
add_golden_test(check_try test/sema/errors_try.nl --check test/golden/sema_try.check)
add_golden_test(run_try_catch test/run/try_catch.nl "" test/run/try_catch.expected)
add_golden_test(run_try_uncaught test/run/try_uncaught.nl "" test/run/try_uncaught.expected)
add_golden_test(ast_const_errors test/parser/const_errors.nl --dump-ast test/golden/const_errors.ast)
add_golden_test(check_const test/sema/errors_const.nl --check test/golden/sema_const.check)
add_golden_test(run_const test/run/const.nl "" test/run/const.expected)
add_golden_test(ast_class test/parser/class.nl --dump-ast test/golden/class.ast)
add_golden_test(ast_class_errors test/parser/class_errors.nl --dump-ast test/golden/class_errors.ast)
add_golden_test(check_class test/sema/errors_class.nl --check test/golden/sema_class.check)
add_golden_test(run_classes test/run/classes.nl "" test/run/classes.expected)
add_golden_test(run_print_throws test/run/print_throws.nl "" test/run/print_throws.expected)
add_golden_test(ast_modules test/parser/modules.nl --dump-ast test/golden/modules.ast)
add_golden_test(ast_module_errors test/parser/module_errors.nl --dump-ast test/golden/module_errors.ast)
add_golden_test(check_extern test/sema/errors_extern.nl --check test/golden/sema_extern.check)
add_golden_test(run_std_math test/run/std_math.nl "" test/run/std_math.expected)
add_golden_test(run_std_math_int test/run/std_math_int.nl "" test/run/std_math_int.expected)
add_golden_test(run_interfaces_extend test/run/interfaces_extend.nl "" test/run/interfaces_extend.expected)
add_golden_test(check_interfaces test/sema/errors_interfaces.nl --check test/golden/sema_interfaces.check)
add_golden_test(run_abstract_final test/run/abstract_final.nl "" test/run/abstract_final.expected)
add_golden_test(run_constructors_overload test/run/constructors_overload.nl "" test/run/constructors_overload.expected)
add_golden_test(run_static_members test/run/static_members.nl "" test/run/static_members.expected)
add_golden_test(run_switch_expr test/run/switch_expr.nl "" test/run/switch_expr.expected)
add_golden_test(tokens_int_literals test/int_literals.nl --dump-tokens test/golden/int_literals.tokens)
add_golden_test(tokens_int_literal_errors test/lexer/int_literal_errors.nl --dump-tokens test/golden/int_literal_errors.tokens)
add_golden_test(run_int_literals test/run/int_literals.nl "" test/run/int_literals.expected)
add_golden_test(ast_bitwise test/parser/bitwise.nl --dump-ast test/golden/bitwise.ast)
add_golden_test(check_bitwise test/sema/errors_bitwise.nl --check test/golden/sema_bitwise.check)
add_golden_test(run_bitwise test/run/bitwise.nl "" test/run/bitwise.expected)
add_golden_test(run_wrapping test/run/wrapping.nl "" test/run/wrapping.expected)
add_golden_test(run_primitive_methods test/run/primitive_methods.nl "" test/run/primitive_methods.expected)
add_golden_test(run_structs test/run/structs.nl "" test/run/structs.expected)
add_golden_test(ast_struct test/parser/struct.nl --dump-ast test/golden/struct.ast)
add_golden_test(run_structs_inline test/run/structs_inline.nl "" test/run/structs_inline.expected)
add_golden_test(run_modules_structs test/modules/structs/main.nl "" test/modules/structs/main.expected)
add_golden_test(check_struct test/sema/errors_struct.nl --check test/golden/sema_struct.check)
add_golden_test(ast_struct_errors test/parser/struct_errors.nl --dump-ast test/golden/struct_errors.ast)
add_golden_test(check_generic_functions test/sema/generic_functions.nl --check test/golden/check_generic_functions.check)
add_golden_test(run_generic_functions test/run/generic_functions.nl "" test/run/generic_functions.expected)
add_golden_test(run_modules_generics test/modules/generics/main.nl "" test/modules/generics/main.expected)
add_golden_test(run_generic_types test/run/generic_types.nl "" test/run/generic_types.expected)
add_golden_test(run_modules_generic_types test/modules/generic_types/main.nl "" test/modules/generic_types/main.expected)
add_golden_test(stress_modules_generic_types test/modules/generic_types/main.nl "" test/modules/generic_types/main.expected)
set_tests_properties(stress_modules_generic_types PROPERTIES ENVIRONMENT NL_GC_STRESS=1)
add_golden_test(check_generic_static test/sema/generic_static.nl --check test/golden/check_generic_static.check)
add_golden_test(check_generic_deep test/sema/generic_deep.nl --check test/golden/check_generic_deep.check)
add_golden_test(check_generic_too_deep test/sema/generic_too_deep.nl --check test/golden/check_generic_too_deep.check)
add_golden_test(check_generic_types test/sema/generic_types.nl --check test/golden/check_generic_types.check)
add_golden_test(check_bounds test/sema/bounds.nl --check test/golden/check_bounds.check)
add_golden_test(run_bounds test/run/bounds.nl "" test/run/bounds.expected)
add_golden_test(run_core_library test/run/core_library.nl "" test/run/core_library.expected)
add_golden_test(check_list_methods test/sema/list_methods.nl --check test/golden/check_list_methods.check)
add_golden_test(run_list_sort test/run/list_sort.nl "" test/run/list_sort.expected)
add_golden_test(run_list_function_methods test/run/list_function_methods.nl "" test/run/list_function_methods.expected)
add_golden_test(run_map test/run/map.nl "" test/run/map.expected)
add_golden_test(run_set test/run/set.nl "" test/run/set.expected)
add_golden_test(run_builtin_interfaces test/run/builtin_interfaces.nl "" test/run/builtin_interfaces.expected)
add_golden_test(check_builtin_interfaces test/sema/builtin_interfaces.nl --check test/golden/check_builtin_interfaces.check)
add_golden_test(check_switch_expr test/sema/errors_switch_expr.nl --check test/golden/sema_switch_expr.check)
add_golden_test(check_null_switch_expr test/sema/null_switch_expr.nl --check test/golden/sema_null_switch_expr.check)
add_golden_test(ast_switch_expr test/parser/switch_expr.nl --dump-ast test/golden/switch_expr.ast)
add_golden_test(ast_switch_expr_errors test/parser/switch_expr_errors.nl --dump-ast test/golden/switch_expr_errors.ast)
add_golden_test(run_modules_static test/modules/static/main.nl "" test/modules/static/main.expected)
add_golden_test(check_static test/sema/errors_static.nl --check test/golden/sema_static.check)
add_golden_test(ast_static test/parser/static.nl --dump-ast test/golden/static.ast)
add_golden_test(ast_static_errors test/parser/static_errors.nl --dump-ast test/golden/static_errors.ast)
add_golden_test(check_abstract_final test/sema/errors_abstract_final.nl --check test/golden/sema_abstract_final.check)
add_golden_test(ast_abstract_final test/parser/abstract_final.nl --dump-ast test/golden/abstract_final.ast)
add_golden_test(run_modules test/modules/basic/main.nl "" test/modules/basic/main.expected)
add_golden_test(check_modules_load test/modules/errors/main.nl --check test/golden/modules_errors.check)
add_golden_test(check_modules_cycle test/modules/cycle/main.nl --check test/golden/modules_cycle.check)
add_golden_test(check_modules_access test/modules/access/main.nl --check test/golden/modules_access.check)
add_golden_test(ast_var_errors test/parser/var_errors.nl --dump-ast test/golden/var_errors.ast)
add_golden_test(check_var test/sema/errors_var.nl --check test/golden/sema_var.check)
add_golden_test(run_var test/run/var.nl "" test/run/var.expected)
add_golden_test(run_access test/run/access.nl "" test/run/access.expected)
add_golden_test(check_access test/sema/errors_access.nl --check test/golden/sema_access.check)
add_golden_test(run_constructors test/run/constructors.nl "" test/run/constructors.expected)
add_golden_test(check_constructors test/sema/errors_constructors.nl --check test/golden/sema_constructors.check)
add_golden_test(ast_constructors test/parser/constructors.nl --dump-ast test/golden/constructors.ast)
add_golden_test(run_modules_ctor test/modules/ctor/main.nl "" test/modules/ctor/main.expected)
add_golden_test(run_inheritance test/run/inheritance.nl "" test/run/inheritance.expected)
add_golden_test(check_inheritance test/sema/errors_inheritance.nl --check test/golden/sema_inheritance.check)
add_golden_test(ast_inheritance test/parser/inheritance.nl --dump-ast test/golden/inheritance.ast)
add_golden_test(ast_inheritance_errors test/parser/inheritance_errors.nl --dump-ast test/golden/inheritance_errors.ast)
add_golden_test(run_modules_inherit test/modules/inherit/main.nl "" test/modules/inherit/main.expected)
add_golden_test(run_foreach test/run/foreach.nl "" test/run/foreach.expected)
add_golden_test(check_foreach test/sema/errors_foreach.nl --check test/golden/sema_foreach.check)
add_golden_test(ast_foreach_errors test/parser/foreach_errors.nl --dump-ast test/golden/foreach_errors.ast)
add_golden_test(run_enums test/run/enums.nl "" test/run/enums.expected)
add_golden_test(check_enums test/sema/errors_enums.nl --check test/golden/sema_enums.check)
add_golden_test(ast_enum_errors test/parser/enum_errors.nl --dump-ast test/golden/enum_errors.ast)
add_golden_test(run_modules_enums test/modules/enums/main.nl "" test/modules/enums/main.expected)
add_golden_test(run_modules_alias test/modules/alias/main.nl "" test/modules/alias/main.expected)
add_golden_test(run_switch test/run/switch.nl "" test/run/switch.expected)
add_golden_test(check_switch test/sema/errors_switch.nl --check test/golden/sema_switch.check)
add_golden_test(ast_switch test/parser/switch.nl --dump-ast test/golden/switch.ast)
add_golden_test(ast_switch_errors test/parser/switch_errors.nl --dump-ast test/golden/switch_errors.ast)
add_golden_test(run_error_objects test/run/error_objects.nl "" test/run/error_objects.expected)
add_golden_test(check_catch test/sema/errors_catch.nl --check test/golden/sema_catch.check)
add_golden_test(run_modules_cyrillic_paths "test/modules/кирилиця/main.nl" "" "test/modules/кирилиця/main.expected")
add_golden_test(run_text test/run/text.nl "" test/run/text.expected)
add_golden_test(run_unicode_escapes test/run/unicode_escapes.nl "" test/run/unicode_escapes.expected)
add_golden_test(check_byte_len test/sema/byte_len.nl --check test/golden/check_byte_len.check)
add_golden_test(run_case_mapping test/run/case_mapping.nl "" test/run/case_mapping.expected)
add_golden_test(run_char_methods test/run/char_methods.nl "" test/run/char_methods.expected)
add_golden_test(check_char_methods_errors test/sema/char_methods_errors.nl --check test/golden/char_methods_errors.check)
add_golden_test(run_string_helpers test/run/string_helpers.nl "" test/run/string_helpers.expected)
add_golden_test(run_string_split_join test/run/string_split_join.nl "" test/run/string_split_join.expected)
add_golden_test(run_modules_string_helpers test/modules/string_helpers/main.nl "" test/modules/string_helpers/main.expected)
add_golden_test(run_gc test/run/gc.nl "" test/run/gc.expected)
add_golden_test(run_function_values test/run/function_values.nl "" test/run/function_values.expected)
add_golden_test(run_closures test/run/closures.nl "" test/run/closures.expected)
add_golden_test(run_assertions test/run/assertions.nl "" test/run/assertions.expected)
add_golden_test(check_closures_errors test/sema/closures_errors.nl --check test/golden/closures_errors.check)
add_golden_test(run_modules_function_values test/modules/function_values/main.nl "" test/modules/function_values/main.expected)

# The same programs again with a collection before every allocation, which exposes any value the collector forgets.
set(stress_tests gc arrays classes inheritance text error_objects try_catch nullable structs structs_inline switch_expr static_members abstract_final constructors_overload interfaces_extend wrapping primitive_methods generic_functions generic_types bounds builtin_interfaces core_library list_sort map set function_values closures list_function_methods unicode_escapes case_mapping char_methods string_helpers string_split_join io_runtime std_io std_io_errors std_os std_random assertions out_of_memory error_utf8 extern_strings utf8_strict)
foreach(name ${stress_tests})
  add_golden_test(stress_${name} test/run/${name}.nl "" test/run/${name}.expected)
  set_tests_properties(stress_${name} PROPERTIES ENVIRONMENT NL_GC_STRESS=1)
endforeach()
add_golden_test(run_io_runtime test/run/io_runtime.nl "" test/run/io_runtime.expected)
# Both runs use the same temporary files.
set_tests_properties(run_io_runtime stress_io_runtime PROPERTIES RESOURCE_LOCK io_runtime_files)
add_golden_test(run_std_io test/run/std_io.nl "" test/run/std_io.expected)
set_tests_properties(run_std_io stress_std_io PROPERTIES RESOURCE_LOCK std_io_files)
add_golden_test(run_std_io_errors test/run/std_io_errors.nl "" test/run/std_io_errors.expected)
set_tests_properties(run_std_io_errors stress_std_io_errors PROPERTIES RESOURCE_LOCK std_io_errors_files)
add_golden_test(run_std_os test/run/std_os.nl "" test/run/std_os.expected)
set_property(TEST run_std_os stress_std_os APPEND PROPERTY ENVIRONMENT "NL_OS_TEST=значення = value")
add_golden_test(run_std_time test/run/std_time.nl "" test/run/std_time.expected)
add_golden_test(run_std_random test/run/std_random.nl "" test/run/std_random.expected)
add_test(NAME cli_program_args
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_program_args.cmake)
add_golden_test(run_error_utf8 test/run/error_utf8.nl "" test/run/error_utf8.expected)
add_golden_test(run_extern_strings test/run/extern_strings.nl "" test/run/extern_strings.expected)
add_golden_test(run_utf8_strict test/run/utf8_strict.nl "" test/run/utf8_strict.expected)
add_golden_test(run_out_of_memory test/run/out_of_memory.nl "" test/run/out_of_memory.expected)
add_golden_test(run_overflow test/run/overflow.nl "" test/run/overflow.expected)
add_golden_test(run_stack_overflow test/run/stack_overflow.nl "" test/run/stack_overflow.expected)
add_golden_test(run_huge_array test/run/huge_array.nl "" test/run/huge_array.expected)
add_golden_test(run_tail_recursion test/run/tail_recursion.nl "" test/run/tail_recursion.expected)
add_golden_test(run_to_string test/run/to_string.nl "" test/run/to_string.expected)
add_golden_test(check_tostring test/sema/errors_tostring.nl --check test/golden/sema_tostring.check)
add_test(NAME cli_optimization_levels
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DBIN=${CMAKE_BINARY_DIR}
    -P ${CMAKE_SOURCE_DIR}/test/cli_optimization_levels.cmake)
add_golden_test(ast_nullable test/parser/nullable.nl --dump-ast test/golden/nullable.ast)
add_golden_test(run_nullable test/run/nullable.nl "" test/run/nullable.expected)
add_golden_test(check_nullable test/sema/errors_nullable.nl --check test/golden/sema_nullable.check)

add_test(NAME cli_dump_tokens COMMAND nickel ${CMAKE_SOURCE_DIR}/test/mainTest.nl --dump-tokens)
set_tests_properties(cli_dump_tokens PROPERTIES PASS_REGULAR_EXPRESSION "3:1 KwFunc func")
add_test(NAME cli_dump_ast COMMAND nickel ${CMAKE_SOURCE_DIR}/test/mainTest.nl --dump-ast)
set_tests_properties(cli_dump_ast PROPERTIES PASS_REGULAR_EXPRESSION "func Main\\(\\) -> void")
add_test(NAME cli_old_flag_rejected COMMAND nickel ${CMAKE_SOURCE_DIR}/test/mainTest.nl -t)
set_tests_properties(cli_old_flag_rejected PROPERTIES PASS_REGULAR_EXPRESSION "unknown option -t; try nickel --help")

function(add_format_test name)
  add_test(NAME format_core_${name}
    COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:format_tool> -DINPUT=${CMAKE_SOURCE_DIR}/test/format/${name}.nl
      -DEXPECTED=${CMAKE_SOURCE_DIR}/test/format/${name}.expected -DOUTPUT=${CMAKE_BINARY_DIR}/format_${name}.out
      "-DFLAGS=${ARGN}" -P ${CMAKE_SOURCE_DIR}/test/run_format.cmake)
endfunction()

add_format_test(messy)
add_format_test(comments)
add_format_test(wrapping --max=40)
add_format_test(next_line --next-line)
add_format_test(tabs_crlf --tabs --crlf)
add_format_test(generics)
add_format_test(templates)

# One source, formatted as if it lay in different folders of a tree of .editorconfig files.
foreach(case spaces tabs tabs/nearer tabs/isolated comments)
  string(REPLACE "/" "_" name ${case})
  set(folder ${CMAKE_SOURCE_DIR}/test/format/editorconfig/${case})
  add_test(NAME format_editorconfig_${name}
    COMMAND ${CMAKE_COMMAND} -DTOOL=$<TARGET_FILE:format_tool> -DINPUT=${CMAKE_SOURCE_DIR}/test/format/editorconfig/input.nl
      -DEXPECTED=${folder}/output.expected -DOUTPUT=${CMAKE_BINARY_DIR}/format_editorconfig_${name}.out
      -DFLAGS=--config-for=${folder}/input.nl -P ${CMAKE_SOURCE_DIR}/test/run_format.cmake)
endforeach()

# Copies of run tests at other optimization levels; the default level is -O2.
function(add_optimization_test prefix original input expected)
  set(name ${prefix}_${original})
  add_golden_test(${name} ${input} ${ARGN} ${expected})
  # These tests use temporary files or environment variables of their own.
  if(original MATCHES "^(io_runtime|std_io|std_io_errors)$")
    set_tests_properties(${name} PROPERTIES RESOURCE_LOCK ${original}_files)
  elseif(original STREQUAL "std_os")
    set_property(TEST ${name} APPEND PROPERTY ENVIRONMENT "NL_OS_TEST=значення = value")
  endif()
endfunction()

foreach(level O0 O3)
  foreach(name ${stress_tests} stack_overflow tail_recursion overflow huge_array)
    add_optimization_test(opt_${level} ${name} test/run/${name}.nl test/run/${name}.expected -${level})
  endforeach()
  add_optimization_test(opt_${level} modules_generic_types test/modules/generic_types/main.nl
    test/modules/generic_types/main.expected -${level})
  add_test(NAME opt_${level}_unit_tests
    COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DLEVEL=-${level}
      -P ${CMAKE_SOURCE_DIR}/test/unit_tests.cmake)
endforeach()

foreach(name ${stress_tests})
  add_optimization_test(opt_O2_stress ${name} test/run/${name}.nl test/run/${name}.expected -O2)
  set_property(TEST opt_O2_stress_${name} APPEND PROPERTY ENVIRONMENT NL_GC_STRESS=1)
endforeach()
add_optimization_test(opt_O2_stress modules_generic_types test/modules/generic_types/main.nl
  test/modules/generic_types/main.expected -O2)
set_property(TEST opt_O2_stress_modules_generic_types APPEND PROPERTY ENVIRONMENT NL_GC_STRESS=1)
add_test(NAME opt_O2_stress_unit_tests
  COMMAND ${CMAKE_COMMAND} -DNICKEL=$<TARGET_FILE:nickel> -DSRC=${CMAKE_SOURCE_DIR} -DLEVEL=-O2
    -P ${CMAKE_SOURCE_DIR}/test/unit_tests.cmake)
set_tests_properties(opt_O2_stress_unit_tests PROPERTIES ENVIRONMENT NL_GC_STRESS=1)

foreach(name run stress opt_O0 opt_O3 opt_O2_stress)
  set_property(TEST ${name}_out_of_memory APPEND PROPERTY ENVIRONMENT NL_HEAP_LIMIT=4000000)
endforeach()

# `cmake --build build --target bench` builds every program in bench/ at -O0 and -O2, then times them one at a time.
file(GLOB NICKEL_BENCH_FILES CONFIGURE_DEPENDS bench/*.nl)
option(NICKEL_BUILD_FUZZ "Build the fuzzers in tools/fuzz" OFF)
if(NICKEL_BUILD_FUZZ)
  include(CheckCXXSourceCompiles)
  set(CMAKE_REQUIRED_FLAGS -fsanitize=address,undefined)
  set(CMAKE_REQUIRED_LINK_OPTIONS -fsanitize=address,undefined)
  check_cxx_source_compiles("int main() { return 0; }" NICKEL_HAS_SANITIZERS)
  add_executable(fuzz_frontend_tool tools/fuzz/frontend.cpp src/lexer.cpp src/ast.cpp src/parser.cpp src/sema.cpp
    src/monomorph.cpp src/loader.cpp)
  target_include_directories(fuzz_frontend_tool PRIVATE src ${CMAKE_BINARY_DIR}/generated)
  target_compile_options(fuzz_frontend_tool PRIVATE -O1 -g)
  target_compile_definitions(fuzz_frontend_tool PRIVATE _GLIBCXX_ASSERTIONS)
  if(NICKEL_HAS_SANITIZERS)
    target_compile_options(fuzz_frontend_tool PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all)
    target_link_options(fuzz_frontend_tool PRIVATE -fsanitize=address,undefined)
  elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(fuzz_frontend_tool PRIVATE -fsanitize=undefined -fsanitize-undefined-trap-on-error)
  endif()
  if(WIN32)
    target_link_options(fuzz_frontend_tool PRIVATE -static ${NICKEL_STACK})
  endif()
  add_test(NAME fuzz_frontend
    COMMAND fuzz_frontend_tool ${CMAKE_SOURCE_DIR}/test ${CMAKE_BINARY_DIR}/fuzz --count 4000)
  set_tests_properties(fuzz_frontend PROPERTIES TIMEOUT 120)

  add_executable(fuzz_programs_tool tools/fuzz/programs.cpp src/lexer.cpp src/ast.cpp src/parser.cpp src/sema.cpp
    src/monomorph.cpp src/loader.cpp src/codegen.cpp src/toolchain.cpp)
  target_include_directories(fuzz_programs_tool PRIVATE src ${CMAKE_BINARY_DIR}/generated)
  target_compile_options(fuzz_programs_tool PRIVATE -O1 -g)
  if(NICKEL_HAS_SANITIZERS)
    target_compile_definitions(fuzz_programs_tool PRIVATE NICKEL_FUZZ_SANITIZERS)
  endif()
  if(WIN32)
    target_link_options(fuzz_programs_tool PRIVATE -static ${NICKEL_STACK})
  endif()
  add_test(NAME fuzz_programs
    COMMAND fuzz_programs_tool ${CMAKE_SOURCE_DIR}/test/run ${CMAKE_BINARY_DIR}/fuzz-programs --count 60)
  set_tests_properties(fuzz_programs PROPERTIES TIMEOUT 900)
endif()

set(NICKEL_BENCH_DIR ${CMAKE_BINARY_DIR}/bench-programs)
file(MAKE_DIRECTORY ${NICKEL_BENCH_DIR})
set(NICKEL_BENCH_PROGRAMS "")
set(NICKEL_BENCH_RUNS "")
foreach(bench_file ${NICKEL_BENCH_FILES})
  get_filename_component(bench_name ${bench_file} NAME_WE)
  foreach(level O0 O2)
    set(program ${NICKEL_BENCH_DIR}/${bench_name}_${level}${CMAKE_EXECUTABLE_SUFFIX})
    add_custom_command(OUTPUT ${program}
      COMMAND nickel ${bench_file} -${level} -o ${program}
      DEPENDS nickel ${bench_file}
      VERBATIM)
    list(APPEND NICKEL_BENCH_PROGRAMS ${program})
    list(APPEND NICKEL_BENCH_RUNS
      COMMAND ${CMAKE_COMMAND} -E echo "${bench_name} -${level}"
      COMMAND ${CMAKE_COMMAND} -E time ${program})
  endforeach()
endforeach()
add_custom_target(bench ${NICKEL_BENCH_RUNS} DEPENDS ${NICKEL_BENCH_PROGRAMS}
  COMMENT "Timing the benchmarks" USES_TERMINAL VERBATIM)
