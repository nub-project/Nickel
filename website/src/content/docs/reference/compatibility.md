---
title: Compatibility and releases
description: What stays stable in 1.x, and what each release added.
sidebar:
  order: 2
---

## The promise

A program that compiles and runs on one 1.x release keeps doing so on every later one.

It covers the syntax, the behaviour of programs, the documented standard library and the documented command line. So you can upgrade within 1.x without editing code.

It does not cover the wording of error messages, development flags missing from `--help`, or the exact code the optimizer produces. Do not build program logic on the text of a runtime error.

New names may be added to the built-in library. They cannot break your program, because your own declaration of the same name takes precedence.

## Releases

| Version | Added |
| --- | --- |
| 1.0.0 (in preparation) | optimization levels and benchmarks, fuzzing, catchable out of memory, a security review, the frozen specification, this site, the promise above |
| 0.12.0 | source excerpts in errors, `nickel format`, `nickel test` and assertions |
| 0.11.0 | Unicode escapes, string helpers, character methods, `std/io`, `std/os`, `std/time`, `std/random` |
| 0.10.0 | function types, lambdas, closures, `map`, `filter`, `reduce`, `forEach`, `sortBy` |
| 0.9.0 | new command line, bit operators and wrapping arithmetic, generics, list methods, `Map`, `Set` |
| 0.8.0 | structs, `switch` expressions, `static`, `abstract`, `final`, several constructors, renaming imports |
| 0.7.0 | nullable types, catchable integer and stack overflow, `toString` |
| 0.6.0 | Unicode text and the garbage collector |
| 0.5.0 | enums, `switch`, `for`-`in`, error objects |
| 0.4.0 | classes, constructors, inheritance, interfaces, access modifiers |
| 0.2.0 and 0.3.0 | the compiler, functions, strings, arrays and lists, errors, modules, `std/math` |
