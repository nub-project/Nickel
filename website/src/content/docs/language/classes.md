---
title: Classes
description: Fields, methods, constructors and static members.
sidebar:
  order: 10
---

A class holds fields and methods. `this` is written explicitly. Classes are references: two variables can share one object.

A class without a constructor is created with a literal; omitted fields get their zero value.

```nl
class Point {
    public float x;
    public float y;

    public func shift(float dx) { this.x += dx; }
}

Point a = Point { x: 1 };
Point b = a;
b.shift(10);
print(a.x, " ", a.y);
```

## Constructors

A class with a constructor is created with `new`, never with a literal. A class may have several constructors; `new` picks the one that fits the arguments.

```nl
class Account {
    string owner;
    int balance;

    public constructor(string owner) { this.owner = owner; }

    public constructor(string owner, int balance) {
        this.owner = owner;
        this.balance = balance;
    }

    public func toString() -> string { return `${this.owner}: ${this.balance}`; }
}

print(new Account("Ann"));
print(new Account("Bob", 50));
```

`print`, `toString` and `${ }` use the object's `public func toString() -> string`; without one, printing an object is a compile error.

A variable of a class type must be given a value, and a field of a class type must be set by the literal or by every constructor. For an optional object, use a [nullable type](/Nickel/language/nullable-types/).

## Static members

`static` members belong to the class.

```nl
class Ticket {
    public static int issued = 0;

    public static func next() -> int {
        Ticket.issued += 1;
        return Ticket.issued;
    }
}

Ticket.next();
print(Ticket.next(), " ", Ticket.issued);
```

See [inheritance and access](/Nickel/language/inheritance/).
