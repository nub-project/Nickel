---
title: Generics
description: One function or type for many element types, with bounds.
sidebar:
  order: 12
---

A type parameter lets one piece of code work with many types without giving up type checking.

```nl run
func last<T>(T[] xs) -> T {
    return xs[xs.len() - 1];
}

print(last([1, 2, 3]) + 1);
print(last(["a", "b"]).len());
```

```text
4
1
```

The compiler knows that the first call returns an `int` and the second a `string`.

## Generic types

Classes, structs and interfaces take type parameters too.

```nl run
class Stack<T> {
    T[] items;

    public func push(T item) { this.items.push(item); }

    public func pop() -> T? {
        if (this.items.len() == 0) { return null; }
        return this.items.pop();
    }
}

Stack<string> history = Stack<string> {};
history.push("open");
history.push("edit");

print(history.pop() ?? "-");
print(history.pop() ?? "-");
print(history.pop() ?? "-");
```

```text
edit
open
-
```

The type arguments of a type are always written (`Stack<string>`). Those of a function are usually inferred. Write them when there is nothing to infer from, as in `empty<int>()`, or when the only clue is inside another generic type: a function `size<K, V>(Map<K, V> m)` is called as `size<string, int>(m)`.

## Bounds

Inside generic code you can copy, store and compare values with `==` and `!=`, and nothing more, because `T` could be anything. A bound says what `T` can do:

```nl run
func largest<T extends Comparable<T>>(T[] xs) -> T {
    T best = xs[0];
    for (T x in xs) {
        if (x.compareTo(best) > 0) { best = x; }
    }
    return best;
}

print(largest([3, 9, 4]));
print(largest(["pear", "apple"]));
```

```text
9
pear
```

Numbers, `bool`, `char`, strings and enums already satisfy the [built-in interfaces](/Nickel/standard-library/interfaces/). Your own types declare `implements`. A parameter takes one bound.

Methods cannot have their own type parameters; write a function that takes the object instead. `Box<int>` and `Box<string>` are unrelated types with separate static members.
