---
title: Compiling
description: What the compiler does, how it reports errors and how fast the result is.
sidebar:
  order: 1
---

`nickel` checks all files of a program, writes LLVM IR, and has `clang` and a C compiler turn it into a native executable. The runtime, including the garbage collector, is linked into it, so the result runs on a machine without Nickel.

## Compile errors

```text
app.nl:3:7: error: the field 'a' of 'P' is private
print(p.a);
      ^
```

You get the file, line, column, message and the line itself. Columns count characters. Errors from several places are reported together, up to 100.

While editing, `nickel app.nl --check` is the fast way to see them, since it builds nothing.

A runtime error that nobody catches looks different, `runtime error: division by zero`, and has no position.

## Optimization

`-O2` is the default. `-O0` builds with no optimization, and `-O3` optimizes harder.

```sh
nickel app.nl -O3 -o app
```

The repository has benchmark programs in `bench/`, run with `cmake --build build --target bench`. Seconds measured on 2026-12-25 on an AMD Ryzen 7 260 with Windows 11 and clang 23.1.7:

| Program | `-O0` | `-O2` |
| --- | --- | --- |
| allocation | 1.49 | 1.27 |
| closures | 1.48 | 1.37 |
| fib | 0.89 | 0.79 |
| float_loop | 1.81 | 0.73 |
| map | 1.28 | 0.88 |
| sort | 1.94 | 0.88 |
| strings | 0.84 | 0.77 |
| structs | 2.33 | 0.84 |

Code with tight loops over numbers and structs gains the most. Code dominated by allocation gains little. These figures compare two levels on one machine and say nothing about other languages.
