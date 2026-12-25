---
title: Compatibility promise
description: What stays stable in 1.x.
sidebar:
  order: 2
---

A program that compiles and runs on a 1.x release keeps doing so on every later 1.y.

The promise covers:

- the syntax,
- the semantics,
- the documented standard library,
- the documented command line.

It does not cover:

- the wording of error messages,
- development flags that are not listed in `--help`,
- the output of the optimizer (`-O` levels).

Adding a name to the built-in core library does not break programs: a declaration of your own hides it.
