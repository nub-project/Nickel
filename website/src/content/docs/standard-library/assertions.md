---
title: Assertions
description: assert, assertEqual, assertNotEqual and fail.
sidebar:
  order: 6
---

Built in, mostly used in [tests](/Nickel/tools/testing/). Each throws an `AssertionError`, a class with a `message` field that prints as its message.

| Function | Throws when |
| --- | --- |
| `assert(condition)` | `condition` is false. |
| `assertEqual(expected, actual)` | `expected != actual`. |
| `assertNotEqual(a, b)` | `a == b`. |
| `fail(message)` | Always. |

`assertEqual` shows both values when their type is `Stringable`. In a generic function, `T` needs that bound for them to be shown.

```nl
try {
    assert(1 + 1 == 2);
    assertNotEqual(1, 2);
    assertEqual(4, 5);
} catch (AssertionError e) {
    print(e.message);
}

try {
    fail("not done yet");
} catch (AssertionError e) {
    print(e);
}
```
