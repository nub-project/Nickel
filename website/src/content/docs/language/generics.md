---
title: Generics
description: Type parameters and bounds.
sidebar:
  order: 16
---

Functions, classes, structs and interfaces may have type parameters. Methods may not.

```nl
func first<T>(T[] xs) -> T {
    return xs[0];
}

class Box<T> {
    public T value;
}

Box<int> box = Box<int> { value: 1 };
Box<Box<string>> nested = Box<Box<string>> { value: Box<string> { value: "deep" } };
print(first([box.value, 2]));
print(nested.value.value);
```

The type arguments of a function are inferred from its arguments or written, as in `first<int>(xs)`. The type arguments of a type are always written. They are not inferred from a generic class argument: for `size<K, V>(Map<K, V> m)` write `size<string, int>(m)`.

## Bounds

A value of a type parameter can be copied, passed, stored and compared with `==` and `!=`. To call methods on it, give it a bound.

```nl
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

A parameter has at most one bound. `int`, `float`, `bool`, `char`, `string` and enums satisfy the [built-in interfaces](/Nickel/standard-library/interfaces/).

## Notes

- `Box<int>` and `Box<string>` are different types, each with its own static members.
- A generic may extend a generic: `class IntBox extends Box<int>`.
- Instantiations that nest more than 32 deep are an error.
