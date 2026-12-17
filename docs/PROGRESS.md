# Progress notes

Facts for later sessions that the code does not show.

- At the start of the 0.9.0 round, `cmake --build build` and `ctest --test-dir build -j8` give 141 passing tests on Windows in about 17 seconds.
- The task runner runs `Check:` commands with `cmd.exe` on Windows. Quote nothing with single quotes. `ctest -R name --no-tests=error` fails when the named test is not registered yet, which is why the checks use it.
- The test `version` compares the binary's version with `VERSION`; it passes after any bump.
- `README.md` documents the old `-t`, `-p`, `-c`, `-r` flags; the command line task and the final documentation task fix it.
- The lexer produces `>>` and `>>=` as single tokens. When generics are parsed, a type argument list closing with `>>` (as in `Box<Box<int>>`) must split that token.
- The parser cannot tell `a < b > (c)` (comparison) from a generic call `a<b>(c)` when `b` is a bare name; it picks the call, as the task rule says. Only a bool-typed comparison chain is affected, and sema should reject the non-generic reading anyway. The "type parameter named like an existing type" check in the parser sees only classes and enums of the same file; sema must repeat it for imported and core library types.
- Generic functions are monomorphized by `monomorphize` (src/monomorph.cpp), run in main after sema and before `--check` returns, so the "too deep" error shows with `--check`. It appends specialised copies (`name$types$n`) to the generic function's module and rewrites `Call::symbol`; codegen skips generic originals. A new Expr or Stmt node type needs a case in both its copy and visit functions.
- The parser works on a copy of the tokens and splits `>>`, `>=` and `>>=` in place when they close type arguments; `Parser::reset` undoes splits when a guess (generic call, generic class literal) fails. Sema, monomorphization and codegen ignore `Type::args`, `ClassDecl::typeParams`, `baseArgs`, `interfaceArgs`, `New::typeArgs` and `ClassLit::typeArgs` so far; `interfaceArgs` is parallel to `interfaces` only until sema rewrites `interfaces`.
