---
title: Inheritance and access
description: Access modifiers, extends, override, abstract and final.
sidebar:
  order: 11
---

## Access

Members are private by default: only the class's own methods use them. `protected` also opens a member to subclasses, `public` to everyone.

## Inheritance

A class extends one class. Methods are virtual: a call runs the method of the object's real class. Replacing a method needs `override` with the same signature. A subclass constructor starts with `super(...)` when the base has a constructor.

```nl
class Animal {
    protected string name;
    public constructor(string name) { this.name = name; }
    public func speak() -> string { return "..."; }
    public func intro() -> string { return this.name + " says " + this.speak(); }
}

class Dog extends Animal {
    public constructor(string name) { super(name); }
    public override func speak() -> string { return "woof"; }
}

Animal pet = new Dog("Rex");
print(pet.intro());
```

`super.name(...)` calls the base version of a method. A list of subclasses is not a list of the base class: `Dog[]` is not `Animal[]`.

## abstract and final

An `abstract` class cannot be created, and its `abstract` methods must be overridden by every concrete subclass. A `final` class cannot be extended, a `final` method cannot be overridden, and a `final` field can be set only in a constructor or a literal.

```nl
abstract class Shape {
    public abstract func area() -> float;
}

final class Square extends Shape {
    final float side;
    public constructor(float side) { this.side = side; }
    public override func area() -> float { return this.side * this.side; }
}

Shape shape = new Square(3);
print(shape.area());
```
