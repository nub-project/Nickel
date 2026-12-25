---
title: Function types, lambdas and closures
description: Functions as values.
sidebar:
  order: 17
---

`func(int, string) -> bool` is the type of a function; without `->` it returns nothing. A nullable or array form is parenthesized: `(func(int) -> int)?`, `(func(int) -> int)[]`.

A top-level function's name is a value of its type. Built-in functions, generic functions and methods are not values.

```nl
func double(int x) -> int { return x * 2; }

func apply(func(int) -> int f, int value) -> int {
    return f(value);
}

print(apply(double, 4));
print(apply((x) => x + 1, 4));
```

## Lambdas

`(x) => x * 2` has an expression body and `() => { ... }` a block body. Parameter types may be left out when the expected function type gives them.

```nl
var square = (int n) => n * n;
func(int, int) -> int add = (a, b) => a + b;
print(square(add(2, 3)));
```

## Closures

A lambda captures the local variables and parameters around it by reference, so both sides see every change.

```nl
func makeCounter() -> func() -> int {
    int count = 0;
    return () => { count++; return count; };
}

func() -> int next = makeCounter();
next();
print(next());
```

This prints `2`.

- The variable of a `for`-`in` loop is new in every iteration; that of a C-style `for` is one variable for the whole loop.
- A captured variable that the lambda assigns is never narrowed from `T?`: copy it into a local first.
- A lambda can use `this` of a class, but not `this` of a struct.
- A function type is assignable to another only when the parameters and result are exactly equal.
