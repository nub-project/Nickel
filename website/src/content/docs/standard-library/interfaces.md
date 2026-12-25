---
title: Built-in interfaces
description: Comparable, Hashable and Stringable.
sidebar:
  order: 7
---

| Interface | Methods | Used by |
| --- | --- | --- |
| `Comparable<T>` | `compareTo(T other) -> int` | `sort()`, bounds |
| `Hashable<T>` | `hashCode() -> int`, `equals(T other) -> bool` | `Map`, `Set` |
| `Stringable` | `toString() -> string` | `assertEqual` messages, bounds |

`int`, `float`, `bool`, `char`, `string` and enums satisfy all three. Classes and structs write `implements`.

```nl
struct Version implements Comparable<Version>, Stringable {
    public int major;
    public int minor;

    public func compareTo(Version other) -> int {
        if (this.major != other.major) { return this.major - other.major; }
        return this.minor - other.minor;
    }

    public func toString() -> string { return `${this.major}.${this.minor}`; }
}

Version[] versions = [Version { major: 1, minor: 2 }, Version { major: 0, minor: 9 }];
versions.sort();
print(versions[0]);
```

A declaration of your own named like a core interface, class or function hides the built-in one.
