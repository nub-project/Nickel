# Security Policy

## What a Nickel program can do

A Nickel program is a native executable with all the rights of the user who runs it. **There is no sandbox.** It can read, write and delete files, read its arguments and the environment, and through `extern func` call C functions, including ones that start other programs. The same holds for every file it imports.

`nickel file.nl` and `nickel test` run the code they compile, so do not use them on source you do not trust.

## Compiling source you do not trust

`--check`, `--emit-ir`, `--dump-tokens`, `--dump-ast`, `-o` and `nickel format` do not run the program. Keep in mind that:

- imports may name any `.nl` file, also one outside the project folder;
- source size and compile time are not limited;
- `--dump-tokens`, `--dump-ast` and `--emit-ir` print the content of the file unfiltered, so it can contain terminal control sequences; error messages filter control characters, but not bidirectional text controls;
- `nickel format` rewrites files; on Windows it can follow symbolic links and junctions in a folder;
- `PATH` and `NL_CFLAGS` decide what the compiler runs and with which options, so they must be trusted.

## What the language guarantees

A program that declares no `extern func`, itself or in the files it imports, is meant to be memory safe; the standard library and the runtime are part of this guarantee. Memory is garbage collected; an index out of range, a null reference, an integer overflow, a division by zero, a stack overflow and running out of memory are catchable errors; strings are always valid UTF-8. If such a program can corrupt memory or read memory it should not, that is a vulnerability.

An `extern func` declaration outside the standard library is the boundary of this guarantee. The compiler cannot check that:

- the declared signature matches the C function;
- C does not change or keep a string it is given;
- memory that C allocated is freed (a returned `malloc`ed string leaks);
- a declaration of one of the runtime's own `nl_*` functions is used correctly.

A string returned by a C function is copied and repaired to valid UTF-8, and a null pointer is an error.

## Reporting a vulnerability

Please report it **privately** to the project maintainer, and **do not** create a public issue:

- Email: nikita.berezhnyj@gmail.com
- Subject: Security Issue in Nickel

A program doing what its own code says, such as removing a file, is not a vulnerability. A crash or unexpected code execution while compiling a source file, or a break of the guarantee above, is one. Using much time or memory on a very large source file is not.

## Supported versions

Only the latest release gets security fixes. A fix is published as a new release.

## Acknowledgements

Thank you for helping us keep this project secure!
