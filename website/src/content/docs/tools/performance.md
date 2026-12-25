---
title: Optimization and benchmarks
description: Optimization levels and measured times.
sidebar:
  order: 4
---

`-O0`, `-O1`, `-O2` and `-O3` choose the optimization level of the built program. The default is `-O2`.

## Benchmarks

The repository keeps benchmark programs in `bench/`:

```sh
cmake --build build --target bench
```

This runs each program at `-O0` and `-O2`. Times in seconds measured on 2026-12-25 (AMD Ryzen 7 260, Windows 11, clang 23.1.7):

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

They compare levels of one compiler on one machine, not Nickel with other languages.
