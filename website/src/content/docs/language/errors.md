---
title: Errors
description: throw, try, catch and finally.
sidebar:
  order: 8
---

`throw` takes a string or an object of any class. Each `catch` names the type it handles; a class also handles its subclasses. The first clause that fits takes the error, and an error that fits none travels outwards.

```nl
class NotFound {
    public string name;
}

func find(string name) {
    if (name == "") { throw "empty name"; }
    throw NotFound { name: name };
}

try {
    find("config");
} catch (NotFound e) {
    print("not found: ", e.name);
} catch (string e) {
    print("error: ", e);
} finally {
    print("done");
}
```

A `try` needs a `catch`, a `finally` or both. `finally` runs on every way out: the normal end, `catch`, `return`, `break`, `continue` and errors. It cannot itself `return`, `break` or `continue` out of the block.

## Runtime errors

Errors raised by the runtime are strings and can be caught the same way:

- index out of range, `pop` from an empty list, `substring` out of range
- division by zero, `integer overflow`, `shift count out of range`
- `toInt` or `toFloat` on text that is not a number
- `stack overflow`, `out of memory`

```nl
try {
    print(toInt("abc"));
} catch (string e) {
    print(e);
}
```

An error nobody catches ends the program with `runtime error: ...` and exit code 1.
