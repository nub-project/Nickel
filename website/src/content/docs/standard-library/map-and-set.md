---
title: Map and Set
description: Built-in hash collections.
sidebar:
  order: 5
---

Both are built in. Keys and set items must be `Hashable`. Contents are listed in insertion order.

## Map&lt;K, V&gt;

| Method | Behaviour |
| --- | --- |
| `put(key, value)` | Adds or replaces. |
| `get(key) -> V?` | `null` when absent. |
| `has(key) -> bool` | |
| `remove(key) -> bool` | Whether the key was there. |
| `len() -> int` | |
| `clear()` | |
| `keys() -> K[]` | |
| `values() -> V[]` | |
| `entries() -> Entry<K, V>[]` | Structs with the fields `key` and `value`. |

```nl
Map<string, int> counts = new Map<string, int>();
for (var word in ["to", "be", "or", "not", "to", "be"]) {
    counts.put(word, (counts.get(word) ?? 0) + 1);
}
for (var entry in counts.entries()) {
    print(`${entry.key}: ${entry.value}`);
}
print(counts.has("be"), " ", counts.remove("or"), " ", counts.len());
print(counts.keys(), counts.values());
counts.clear();
```

## Set&lt;T&gt;

| Method | Behaviour |
| --- | --- |
| `add(item) -> bool` | `false` if already there. |
| `has(item) -> bool` | |
| `remove(item) -> bool` | |
| `len() -> int` | |
| `clear()` | |
| `items() -> T[]` | |

```nl
Set<int> seen = new Set<int>();
print(seen.add(1), " ", seen.add(1));
print(seen.has(1), " ", seen.len(), " ", seen.items());
print(seen.remove(1));
seen.clear();
```
