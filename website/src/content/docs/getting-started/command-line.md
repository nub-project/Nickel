---
title: Command line
description: Every option of the nickel command.
sidebar:
  order: 3
---

```text
nickel <file.nl> [option]
nickel <file.nl> -o <exe>
nickel <file.nl> -- <argument>...
nickel format [option] <file-or-folder>...
nickel test [option] [<file-or-folder>...]
```

With no option, `nickel file.nl` builds in a temporary directory, runs the program, deletes the executable and exits with the program's exit code.

| Option | What it does |
| --- | --- |
| `-- <args>` | Run and pass the rest of the line to the program. |
| `-o <exe>` | Build an executable and do not run it. |
| `-O0` to `-O3` | Optimization level. `-O2` is the default. Also works with `test`. |
| `--check` | Check names and types without building. |
| `--emit-ir` | Print the LLVM IR. |
| `-h`, `--help` | Print the usage. |
| `-V`, `--version` | Print the version. |

`-o`, `--check` and `--emit-ir` come after the file, and only one of them can be used.

[`nickel format`](/Nickel/tools/format/) rewrites source files in a standard layout. [`nickel test`](/Nickel/tools/testing/) runs tests.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success. |
| 1 | A compile error, a runtime error nobody caught, a failed test, or a file that `format --check` would change. |
| 2 | A usage error: no file, an unknown option, a missing path. |

A program can choose its own code with `exit` from [`std/os`](/Nickel/standard-library/os/).

## Environment variables

| Variable | Effect |
| --- | --- |
| `NL_CFLAGS` | Extra flags for `clang` and the C compiler. |
| `NL_HEAP_LIMIT` | A program treats this many live bytes as all the memory there is. |
