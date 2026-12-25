---
title: Functions
description: Declaring and calling functions.
sidebar:
  order: 5
---

The result type follows `->`. A function without it (or with `-> void`) returns nothing.

```nl
func add(int a, int b) -> int {
    return a + b;
}

func greet(string name) {
    print("Hi, ", name);
}

greet("Ann");
print(add(2, 3));
```

Functions may be called before they are declared, and can be recursive. Runaway recursion throws the catchable error `stack overflow`.

```nl
func forever(int n) -> int {
    return forever(n + 1) + 1;
}

try {
    print(forever(0));
} catch (string e) {
    print(e);
}
```

A function reads the top-level variables of its file. Reading one before its declaration has run throws a catchable error.

See also [generics](/Nickel/language/generics/) and [function types and lambdas](/Nickel/language/function-values/).
