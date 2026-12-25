---
title: Errors
description: Throwing, catching, custom error types and cleanup.
sidebar:
  order: 13
---

`throw` stops the current work and passes a value up until a `catch` takes it. If none does, the program ends with `runtime error: ...` and exit code 1.

```nl run
func withdraw(int balance, int amount) -> int {
    if (amount > balance) { throw "not enough money"; }
    return balance - amount;
}

try {
    print(withdraw(100, 30));
    print(withdraw(100, 300));
    print("not reached");
} catch (string problem) {
    print("failed: ", problem);
}
```

```text
70
failed: not enough money
```

Functions do not declare what they throw.

## Your own error types

A string is enough for a message. When the caller needs details, or wants to react to one kind of failure only, throw an object. A `catch` clause takes errors of its type and its subclasses, and the first clause that fits wins.

```nl run
class MissingKey {
    public string key;
}

func load(string key) -> int {
    if (key == "port") { return 8080; }
    if (key == "") { throw "empty key"; }
    throw MissingKey { key: key };
}

for (var key in ["port", "host", ""]) {
    try {
        print(load(key));
    } catch (MissingKey e) {
        print("add '", e.key, "' to the settings");
    } catch (string problem) {
        print(problem);
    }
}
```

```text
8080
add 'host' to the settings
empty key
```

Order clauses from the most specific to the most general; a clause that an earlier one already covers does not compile.

## Cleaning up

A `finally` block runs however the `try` is left: normally, by an error, or by `return`, `break` or `continue`. Use it for things the garbage collector does not handle, mainly closing files.

```nl run
func work(bool fail) {
    try {
        print("open");
        if (fail) { throw "broken"; }
        print("done");
    } finally {
        print("close");
    }
}

work(false);
try { work(true); } catch (string e) { print(e); }
```

```text
open
done
close
open
close
broken
```

## Errors the runtime raises

These are strings, so `catch (string e)` handles them:

| Cause | Message looks like |
| --- | --- |
| index past the end | `index 5 out of range for length 1` |
| `toInt` or `toFloat` on other text | `invalid integer 'abc'` |
| dividing by zero | `division by zero` |
| a result that does not fit in `int` | `integer overflow` |
| recursion that does not end | `stack overflow` |
| no memory left | `out of memory` |

The wording of messages may change between releases, so do not compare against it in program logic.

Some failures are better expressed as a value: see [null or an error](/Nickel/language/nullable-types/#null-or-an-error).
