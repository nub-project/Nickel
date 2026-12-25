---
title: Classes
description: Objects with fields and methods, two ways to create them, and static members.
sidebar:
  order: 7
---

A class bundles data with the functions that work on it. Members are private unless you say otherwise, and `this` is always written out.

```nl run
class Account {
    string owner;
    int balance;

    public constructor(string owner) { this.owner = owner; }

    public func deposit(int amount) {
        if (amount <= 0) { throw "deposit must be positive"; }
        this.balance += amount;
    }

    public func toString() -> string { return `${this.owner}: ${this.balance}`; }
}

Account mine = new Account("Ann");
mine.deposit(50);
print(mine);
```

```text
Ann: 50
```

`balance` is private, so the rule in `deposit` cannot be bypassed: `mine.balance = -1;` outside the class is a compile error.

`print` and `${ }` use the object's `public func toString() -> string`. Printing an object that has none does not compile.

## Constructor or literal

There are two ways to create an object, and a class gets exactly one of them.

A class without a constructor is built with a literal. It suits plain data with public fields. Fields you leave out get their zero value.

```nl run
class Settings {
    public string theme;
    public int fontSize;
}

Settings settings = Settings { theme: "dark" };
print(settings.theme, " ", settings.fontSize);
```

```text
dark 0
```

A class with a constructor is built with `new`. It suits objects that must start in a valid state. There can be several constructors, and `new` picks the one that fits the arguments.

```nl run
class Timer {
    public int seconds;

    public constructor(int seconds) { this.seconds = seconds; }

    public constructor(int minutes, int seconds) {
        this.seconds = minutes * 60 + seconds;
    }
}

print(new Timer(45).seconds, " ", new Timer(2, 5).seconds);
```

```text
45 125
```

A field whose type is a class has no zero value, so every constructor or literal must set it. If it may be absent, declare it [`T?`](/Nickel/language/nullable-types/).

## Objects are references

Assigning an object does not copy it.

```nl run
class Counter { public int value; }

Counter a = Counter {};
Counter b = a;
b.value++;
print(a.value);
```

```text
1
```

If you want copies, use a [struct](/Nickel/language/structs/).

## Static members

`static` members belong to the class and not to one object.

```nl run
class Ticket {
    static int issued = 0;
    public int number;

    constructor(int number) { this.number = number; }

    public static func next() -> Ticket {
        Ticket.issued++;
        return new Ticket(Ticket.issued);
    }
}

Ticket.next();
print(Ticket.next().number);
```

```text
2
```

Here the constructor is private, so `Ticket.next()` is the only way to get a ticket.
