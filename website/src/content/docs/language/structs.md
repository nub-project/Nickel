---
title: Structs
description: Values that are copied, and when to prefer them over classes.
sidebar:
  order: 8
---

A struct looks like a class but behaves like a number: assigning it, passing it or storing it makes a copy.

```nl run
struct Point {
    public int x;
    public int y;

    public func moveRight(int by) { this.x += by; }
}

Point start = Point { x: 1, y: 2 };
Point end = start;
end.moveRight(10);

print(start.x, " ", end.x);
print(start == end);
```

```text
1 11
false
```

`moveRight` changed `end` only. `==` compares structs field by field.

The same copying applies inside lists. `points[0]` hands you the element in place when you assign to a field or call a method on it, while `Point p = points[0];` gives you a separate copy.

## Struct or class

| Choose a struct when | Choose a class when |
| --- | --- |
| it is a small value: a point, a date, money | it has an identity: an account, a connection |
| two with equal fields are the same thing | two with equal fields are still different things |
| changes should stay local | several places must see the changes |
| you need no inheritance | you need `extends` |

## What structs can and cannot do

A struct has fields, methods, constructors and static members, and may implement [interfaces](/Nickel/language/inheritance/#interfaces). Converting one to an interface copies it.

It cannot extend another type or be extended. It cannot contain itself; use `Point?` for a field that refers to the same type. A `const` struct cannot have its fields changed. A struct with a field of a class type has no zero value, so it must be initialized.
