---
title: Structs
description: Value types.
sidebar:
  order: 12
---

A struct is a value type: assigning, passing, returning and storing it copies it. Inside arrays, lists and fields it sits inline.

```nl
struct Point {
    public float x;
    public float y;

    public func moveBy(float dx) { this.x += dx; }
}

Point a = Point { x: 1, y: 2 };
Point b = a;
b.moveBy(10);
print(a.x, " ", b.x);
print(a == b);
```

This prints `1 11` and `false`.

- A struct has fields, methods, constructors and static members and may implement interfaces.
- It cannot extend or be extended, and cannot contain itself (use `Point?` for that).
- `==` and `!=` compare field by field; the fields must be numbers, `bool`, `char`, `string`, enums, structs or class references.
- A struct declared without a value is zero-valued, unless a field is a class reference.
- A `const` struct cannot have a field changed.
- Converting a struct to an interface copies it into a heap object.
