# Contributing to Nickel

## Build and test

You need a C++20 compiler (GCC or Clang), CMake 3.20 or later, Ninja, `clang` and a C compiler.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure   # add -j8 to run in parallel
ctest --test-dir build -R run_structs        # one test
```

The documentation site is in `website/`:

```sh
npm --prefix website ci
npm --prefix website run build
npm --prefix website run samples   # checks the code samples with build/nickel
```

## Golden tests

Each test runs `nickel` on a file from `test/` and compares the output with a stored expectation (`test/golden/`, `test/run/*.expected`).

- Register a test in `CMakeLists.txt` with `add_golden_test(name input flag expected)`. A run test that allocates also goes into the `stress_*` list.
- Generate an expected file by running the compiler and read it before committing.
- Never edit an existing expected file to make a failure go away. A changed expectation is a behaviour change.
- Do not reformat existing `.nl` files in `test/`: expected files contain line and column numbers.

## Branches and commits

- Cut a `type/description` branch from `dev` and open the pull request into `dev`.
- Commits follow [Conventional Commits](https://www.conventionalcommits.org/), subject line only: `feat: add split and join`.
- Format C++ with `.clang-format`. Write English everywhere.

## Adding a language feature

1. Grammar: [`grammar.md`](website/src/content/docs/reference/grammar.md).
2. `src/lexer`: tokens. Prefer a contextual keyword to a new reserved word.
3. `src/parser` and `src/ast`: syntax tree.
4. `src/sema`: names and types.
5. `src/codegen`, and `runtime/rt.c` when the runtime is involved.
6. Tests, including the errors.
7. Documentation in `website/src/content/docs/`.

What can be ordinary code belongs in the core library, `lib/core/`.

## Development flags

`--dump-tokens` prints the tokens, `--dump-ast` the syntax tree, `--emit-ir` the LLVM IR, and `--plain-diagnostics` prints errors without the source line.

## Releases

Change `VERSION` and merge `dev` into `main`; the release workflow builds, tags and publishes.

## Issues

Report bugs and suggestions in [GitHub issues](https://github.com/nub-project/Nickel/issues). Report vulnerabilities as described in [SECURITY.md](SECURITY.md).
