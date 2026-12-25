---
title: Built-in interfaces
description: Make your types sortable, usable as keys and printable.
sidebar:
  order: 4
---

Sorting, hash collections and printing rely on three interfaces. Numbers, `bool`, `char`, strings and enums implement them already. Your classes and structs add `implements`.

| Interface | Methods to write | Gives you |
| --- | --- | --- |
| `Comparable<T>` | `compareTo(T other) -> int` | `sort()` |
| `Hashable<T>` | `hashCode() -> int`, `equals(T other) -> bool` | `Map` keys and `Set` items |
| `Stringable` | `toString() -> string` | readable `assertEqual` failures, generic printing |

## Sorting your own type

```nl run
struct Version implements Comparable<Version> {
    public int major;
    public int minor;

    public func compareTo(Version other) -> int {
        if (this.major != other.major) { return this.major - other.major; }
        return this.minor - other.minor;
    }

    public func toString() -> string { return `${this.major}.${this.minor}`; }
}

Version[] releases = [Version { major: 1, minor: 2 }, Version { major: 0, minor: 9 }];
releases.sort();
for (var release in releases) { print(release); }
```

```text
0.9
1.2
```

## Using your own type as a key

Two keys are the same when `equals` says so, and equal keys must give the same `hashCode`. Combine the hashes of the fields that `equals` compares.

```nl run
struct Cell implements Hashable<Cell> {
    public int row;
    public int column;

    public func hashCode() -> int {
        return this.row.hashCode().wrappingMul(31).wrappingAdd(this.column.hashCode());
    }

    public func equals(Cell other) -> bool {
        return this.row == other.row && this.column == other.column;
    }
}

Set<Cell> visited = new Set<Cell>();
visited.add(Cell { row: 1, column: 2 });
print(visited.has(Cell { row: 1, column: 2 }));
```

```text
true
```
