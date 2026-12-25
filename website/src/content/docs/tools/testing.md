---
title: nickel test
description: Writing and running tests.
sidebar:
  order: 2
---

Tests live in files named `*.test.nl`. A `test "name" { ... }` block is a function that sees the declarations of its file and its imports.

```nl-fragment
import { add } from "./math.nl";

test "adds numbers" {
    assertEqual(4, add(2, 2));
}
```

```sh
nickel test                      # every *.test.nl under the current folder
nickel test tests/ math.test.nl  # chosen folders and files
nickel test --filter adds        # only tests whose name contains "adds"
```

A test passes when its block ends without an error. The output is `PASS name` or `FAIL name: message` for each test and then `N passed, M failed`. The exit code is 1 when something failed and 2 for a usage error. Finding no tests is not an error.

`-O0` to `-O3` choose the optimization level.

## Rules

- A test block appears only at the top level of a `*.test.nl` file, with a unique string literal as its name.
- A `*.test.nl` file cannot be imported.
- `test` is not reserved: it can still name a variable, function or type.

The available checks are the [assertions](/Nickel/standard-library/assertions/).
