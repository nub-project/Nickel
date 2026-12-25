---
title: Lists, Map and Set
description: Searching, sorting and transforming lists, and the built-in hash collections.
sidebar:
  order: 2
---

All of this is built in. The basics of lists are in [arrays and lists](/Nickel/language/arrays-and-lists/).

## Working with a list

`filter`, `map` and `reduce` leave the original alone and give a new result. `sort` and `sortBy` reorder the list itself.

```nl run
struct Order {
    public string customer;
    public int total;
}

Order[] orders = [
    Order { customer: "Ann", total: 250 },
    Order { customer: "Bob", total: 40 },
    Order { customer: "Cid", total: 120 }
];

var big = orders.filter((o) => o.total >= 100);
big.sortBy((a, b) => a.total - b.total);
print(big.map((o) => o.customer));
print(orders.reduce(0, (sum, o) => sum + o.total));
orders.forEach((o) => { print(o.customer); });
```

```text
["Cid", "Ann"]
410
Ann
Bob
Cid
```

| Method | What it does |
| --- | --- |
| `len()` | number of elements |
| `push(x)`, `pop()` | add to or take from the end (lists only) |
| `contains(x)`, `indexOf(x)` | search with `==`; `indexOf` gives `-1` when absent |
| `sort()` | stable, in place; the elements must be `Comparable` |
| `sortBy(compare)` | the same, with your own `compare(a, b)` that returns negative, zero or positive |
| `map(f)` | a new list of `f(x)` |
| `filter(f)` | a new list of the elements where `f(x)` is true |
| `reduce(initial, f)` | combines from the left with `f(result, x)` |
| `forEach(f)` | calls `f` for each element |

For classes, `contains` and `indexOf` ask whether it is the same object, not an equal one.

## Map

A `Map` stores a value under each key and finds it quickly.

```nl run
Map<string, int> stock = new Map<string, int>();
stock.put("apple", 3);
stock.put("pear", 5);
stock.put("apple", 4);          // replaces the old value

print(stock.get("apple") ?? 0);
print(stock.get("kiwi") ?? 0);  // get returns null for a missing key
print(stock.has("pear"), " ", stock.len());
stock.remove("pear");
print(stock.keys());
```

```text
4
0
true 2
["apple"]
```

| Method | What it does |
| --- | --- |
| `put(key, value)` | add or replace |
| `get(key) -> V?` | the value or `null` |
| `has(key)` | whether the key is there |
| `remove(key) -> bool` | delete; true if it was there |
| `len()`, `clear()` | size; empty it |
| `keys()`, `values()` | copies as lists |
| `entries() -> Entry<K, V>[]` | a list of structs with `key` and `value` |

## Set

A `Set` keeps each item once, so it answers "have I seen this?".

```nl run
Set<string> seen = new Set<string>();
for (var word in ["a", "b", "a"]) {
    if (!seen.add(word)) { print("again: ", word); }
}
print(seen.items(), " ", seen.has("b"));
```

```text
again: a
["a", "b"] true
```

`add` returns `false` when the item is already there. A set also has `remove`, `len` and `clear`.

Both collections keep the order in which things were first added. Keys and items must be [`Hashable`](/Nickel/standard-library/interfaces/).
