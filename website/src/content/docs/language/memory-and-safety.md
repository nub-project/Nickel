---
title: Memory and safety
description: The garbage collector, runtime checks and the extern boundary.
sidebar:
  order: 18
---

## Garbage collector

You never free memory and never write ownership or lifetime annotations. The collector reclaims what the program can no longer reach, including cycles.

It does not close files: call `close()`, usually in `finally`. There are no finalizers.

`memoryUsed()` returns the bytes of heap in use and `gc()` runs a collection.

```nl
int[] data = [1, 2, 3];
gc();
print(memoryUsed() > 0, " ", data.len());
```

## What is checked

These are errors you can [catch](/Nickel/language/errors/), not memory corruption: an index out of range, integer overflow, division by zero, runaway recursion, reading a global too early, and running out of memory. `null` is checked at compile time.

A `Map` or `Set` whose `put` or `add` ran out of memory is left in no particular state. A list is left unchanged by a failed `push`.

## The extern boundary

`extern func` declares a C function that the linker resolves. It exists for the standard library, takes and returns only `int`, `float` and `string`, and is the one place where memory safety ends: a wrong signature, or C code that keeps or modifies a string it was given, can break the program.

Nickel programs are not sandboxed. A program has full access to files, the environment and the process.
