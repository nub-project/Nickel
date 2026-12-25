---
title: Inheritance and interfaces
description: Sharing behaviour with extends, and agreeing on methods with interfaces.
sidebar:
  order: 9
---

Nickel has two tools for treating different types alike. Use an interface when types only need to offer the same methods. Use inheritance when they also share fields and code.

## Interfaces

An interface lists method signatures. A class or struct that `implements` it must have each of them as a public method.

```nl run
interface Notifier {
    func send(string text);
}

class Email implements Notifier {
    public func send(string text) { print("email: ", text); }
}

class Sms implements Notifier {
    public func send(string text) { print("sms: ", text); }
}

func alert(Notifier[] channels, string text) {
    for (var channel in channels) { channel.send(text); }
}

alert([Email {}, Sms {}], "disk is full");
```

```text
email: disk is full
sms: disk is full
```

`alert` knows nothing about email or SMS, so adding a third channel does not change it.

A type can implement several interfaces, and an interface can extend several others: `interface Product extends Named, Priced { }`.

## Inheritance

A class extends at most one class. The subclass gets its fields and methods, and can replace a method with `override`. The call goes to the method of the object's real class, whatever the type of the variable.

```nl run
class Employee {
    protected string name;
    public constructor(string name) { this.name = name; }
    public func bonus() -> int { return 100; }
    public func summary() -> string { return `${this.name}: ${this.bonus()}`; }
}

class Manager extends Employee {
    public constructor(string name) { super(name); }
    public override func bonus() -> int { return super.bonus() * 3; }
}

Employee boss = new Manager("Ann");
print(boss.summary());
```

```text
Ann: 300
```

A subclass constructor starts with `super(...)` when the base class has a constructor, and `super.bonus()` calls the version that was replaced.

A `Manager` can be used wherever an `Employee` is expected, but a `Manager[]` is not an `Employee[]`: otherwise someone could push a plain employee into a list of managers.

## Who can see a member

| Modifier | Visible to |
| --- | --- |
| none or `private` | the class itself |
| `protected` | the class and its subclasses |
| `public` | everyone |

## abstract and final

An `abstract` class cannot be created. It can declare methods without a body that every concrete subclass must write. `final` says the opposite: a `final` class cannot be extended, and a `final` method cannot be overridden.

```nl run
abstract class Report {
    public func render() -> string { return `== ${this.title()} ==`; }
    protected abstract func title() -> string;
}

final class Sales extends Report {
    protected override func title() -> string { return "Sales"; }
}

Report report = Sales {};
print(report.render());
```

```text
== Sales ==
```

A `final` field can be set only in a constructor or a literal.
