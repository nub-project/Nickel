---
title: List and array methods
description: Searching, sorting and transforming.
sidebar:
  order: 4
---

| Method | On | Behaviour |
| --- | --- | --- |
| `len() -> int` | arrays, lists | Number of elements. |
| `push(x)` | lists | Appends. |
| `pop()` | lists | Removes and returns the last element; throws on an empty list. |
| `contains(x) -> bool` | arrays, lists | Uses `==`, so classes compare by identity. |
| `indexOf(x) -> int` | arrays, lists | Position, or `-1`. |
| `sort()` | arrays, lists | In place and stable; elements must be `Comparable`. |
| `sortBy(compare)` | arrays, lists | Sorts by `compare(a, b)`: negative, zero or positive. |
| `map(f)` | arrays, lists | A new list of `f(x)`. |
| `filter(f)` | arrays, lists | A new list of the elements where `f(x)` is true. |
| `reduce(initial, f)` | arrays, lists | Folds from the left with `f(result, x)`. |
| `forEach(f)` | arrays, lists | Calls `f` on every element. |

If `compare` throws during a sort, the elements are left in no particular state.

```nl
int[] numbers = [5, 2, 8, 1];
var big = numbers.filter((x) => x > 1);
big.sortBy((a, b) => b - a);
print(big.map((x) => x * 10));
print(numbers.reduce(0, (total, x) => total + x));
numbers.sort();
print(numbers, " ", numbers.contains(8), " ", numbers.indexOf(5));
numbers.forEach((x) => { print(x); });
```
