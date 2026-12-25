---
title: Memory and safety
description: What the garbage collector does, what is checked, and where safety ends.
sidebar:
  order: 15
---

You allocate objects and never free them. A garbage collector reclaims whatever the program can no longer reach, including objects that point at each other. There are no lifetimes or ownership rules to satisfy.

## When it runs

A collection happens during an allocation, once the program has allocated as much as was alive after the previous one (at least 1 MiB). You normally do nothing about it. `memoryUsed()` tells you the size of the heap and `gc()` forces a collection, which helps when you are looking for something that stays alive by mistake.

The collector frees memory only. A file stays open until you call `close()`, so close it in [`finally`](/Nickel/language/errors/#cleaning-up).

## What is checked

A mistake ends in a message and never in corrupted memory. The compiler rejects type errors and unhandled `null`. While the program runs, these are caught and can be handled with `try`:

- an index outside an array, list or string,
- integer overflow and division by zero,
- recursion that runs out of stack,
- a global read before its declaration has run,
- running out of memory.

After an `out of memory` error a list is as it was before the failed `push`, but a `Map` or `Set` that failed during `put` or `add` should be discarded.

## Where safety ends

`extern func` declares a function written in C. It can pass only `int`, `float` and `string`, and the compiler has to believe the declaration. A wrong signature, or C code that keeps or changes a string it was given, can crash or corrupt the program. The standard library uses it; ordinary programs rarely need it.

Safety here means memory safety. There is no sandbox: a Nickel program can do with files, the environment and processes whatever its user can.
