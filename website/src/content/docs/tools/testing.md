---
title: nickel test
description: Writing tests, assertions and running them.
sidebar:
  order: 3
---

Testing is part of the toolchain. Put tests in files ending in `.test.nl`, next to the code they test.

`cart.nl`:

```nl-fragment
export func total(int[] prices) -> int {
    return prices.reduce(0, (sum, p) => sum + p);
}
```

`cart.test.nl`:

```nl-fragment
import { total } from "./cart.nl";

test "adds the prices" {
    assertEqual(30, total([10, 20]));
}

test "an empty cart costs nothing" {
    assertEqual(0, total([]));
}
```

```sh
nickel test
```

```text
PASS adds the prices
PASS an empty cart costs nothing
2 passed, 0 failed
```

## Running

```sh
nickel test                      # everything under the current folder
nickel test tests cart.test.nl   # these folders and files
nickel test --filter cart        # tests with "cart" in the name
```

The exit code is 1 if any test fails. `-O0` to `-O3` work here too. Finding no tests is not an error, so check the count in CI if that matters.

## Assertions

A test passes when its block finishes without an error. Assertions throw an `AssertionError` when the expectation does not hold.

| Function | Fails when |
| --- | --- |
| `assert(condition)` | the condition is false |
| `assertEqual(expected, actual)` | the two differ |
| `assertNotEqual(a, b)` | the two are equal |
| `fail(message)` | always |

A failed `assertEqual` shows both values when their type is printable, as `FAIL adds the prices: expected 31 but got 30`.

They are ordinary functions, so you can use them outside tests and catch the error:

```nl run
try {
    assertEqual(4, 5);
} catch (AssertionError e) {
    print(e.message);
}
```

```text
expected 4 but got 5
```

To test that something throws, call it inside `try` and `fail` after it:

```nl-fragment
test "rejects text" {
    try {
        toInt("x");
        fail("expected an error");
    } catch (string expected) { }
}
```

This block belongs in a `.test.nl` file.

## Rules

- `test` blocks appear only at the top level of a `.test.nl` file, each with its own name.
- A test file sees what it declares and imports. Other files cannot import it.
- `test` is not a reserved word, so it can still name a variable elsewhere.
