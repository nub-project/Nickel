---
title: Interfaces
description: Method signatures shared by classes and structs.
sidebar:
  order: 13
---

An interface lists public method signatures. A class or struct that `implements` it needs a public method with the same name and signature for each. A class can implement several.

```nl
interface Speaker {
    func speak() -> string;
}

class Cat implements Speaker {
    public func speak() -> string { return "meow"; }
}

struct Robot implements Speaker {
    public func speak() -> string { return "beep"; }
}

func announce(Speaker speaker) {
    print(speaker.speak());
}

announce(Cat {});
announce(Robot {});
```

An interface may extend any number of interfaces:

```nl
interface Named { func name() -> string; }
interface Priced { func price() -> int; }
interface Product extends Named, Priced { }

class Pen implements Product {
    public func name() -> string { return "pen"; }
    public func price() -> int { return 3; }
}

Product item = Pen {};
print(item.name(), ": ", item.price());
```

See also the [built-in interfaces](/Nickel/standard-library/interfaces/).
