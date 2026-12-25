---
title: Command line
description: Running, building and checking programs with the nickel command.
sidebar:
  order: 4
---

```text
nickel <file.nl> [option]
nickel <file.nl> -o <exe>
nickel <file.nl> -- <argument>...
nickel format [option] <file-or-folder>...
nickel test [option] [<file-or-folder>...]
nickel lsp
```

## Everyday use

```sh
nickel app.nl                     # build in a temporary folder, run, clean up
nickel app.nl -- in.txt --fast    # everything after -- goes to the program
nickel app.nl -o app              # build an executable, do not run it
nickel app.nl --check             # only look for errors
```

Options come after the file name. `-o`, `--check` and `--emit-ir` exclude each other.

| Option | What it does |
| --- | --- |
| `-- <args>` | Run and pass the rest of the line to the program. |
| `-o <exe>` | Build an executable. |
| `--check` | Check names and types. |
| `--emit-ir` | Print the LLVM IR. |
| `-O0` to `-O3` | [Optimization level](/Nickel/tools/compiling/), `-O2` by default. |
| `-h`, `--help` | Print the usage. |
| `-V`, `--version` | Print the version. |

The subcommands have their own pages: [`nickel format`](/Nickel/tools/format/), [`nickel test`](/Nickel/tools/testing/) and, for `nickel lsp`, [Editors](/Nickel/tools/editors/).

## Exit codes

When you run a program, `nickel` exits with the program's own code, so scripts can rely on it.

| Code | Meaning |
| --- | --- |
| 0 | Success. |
| 1 | A compile error, an uncaught runtime error, a failed test, or a file that `format --check` would change. |
| 2 | Wrong usage: no file, an unknown option, a missing path. |

A program sets its own code with `exit` from [`std/os`](/Nickel/standard-library/system/).

## Environment variables

| Variable | Effect |
| --- | --- |
| `NL_CFLAGS` | Extra flags for `clang` and the C compiler. |
| `NL_HEAP_LIMIT` | Read by the built program: treat this many live bytes as all the memory there is. |
