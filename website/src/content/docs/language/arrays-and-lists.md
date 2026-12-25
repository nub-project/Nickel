---
title: Arrays and lists
description: Fixed-length arrays and growable lists.
sidebar:
  order: 7
---

`int[3]` is an array with a fixed length that is part of the type. `int[]` is a list that grows with `push` and shrinks with `pop`.

```nl
int[3] scores = [90, 75, 60];
string[] names = ["Ann", "Bob"];
names.push("Cid");
names.pop();
scores[1] += 5;

for (int i = 0; i < scores.len(); i++) {
    print(scores[i]);
}
print(names, " ", scores);
```

Without a declared type, `[ ... ]` is a list of the first element's type.

Arrays and lists are references: assigning one or passing it to a function shares the same data. `==` does not compare them.

```nl
int[] a = [1];
int[] b = a;
b.push(2);
print(a);
```

The leftmost bracket is the outermost: `int[2][]` is an array of two lists.

An index out of range and `pop` on an empty list are runtime errors that can be [caught](/Nickel/language/errors/).

```nl
int[] xs = [1, 2];
try {
    print(xs[5]);
} catch (string e) {
    print(e);
}
```

Lists have [methods](/Nickel/standard-library/lists/) such as `sort`, `contains`, `map` and `filter`.
