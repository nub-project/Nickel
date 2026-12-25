---
title: Arrays and lists
description: Lists that grow, arrays of fixed length, and how they are shared.
sidebar:
  order: 6
---

Use a list, `int[]`, unless the number of elements is part of the problem, such as the 7 days of a week. Then use an array, `int[7]`, whose length is part of the type and never changes.

```nl run
string[] tasks = ["write", "test"];
tasks.push("ship");
tasks[0] = "design";
print(tasks, " ", tasks.len());

tasks.pop();
print(tasks);

int[7] rainfall;              // seven zeros
rainfall[2] = 5;
print(rainfall);
```

```text
["design", "test", "ship"] 3
["design", "test"]
[0, 0, 5, 0, 0, 0, 0]
```

The type of `[1, 2]` comes from where it is used. With `var` or no declared type it is a list.

## Lists are shared

A list is a reference. Assigning it or passing it to a function hands over the same list, and changes are visible to everyone who holds it.

```nl run
func addGuest(string[] guests) {
    guests.push("Zoe");
}

string[] party = ["Ann"];
addGuest(party);
print(party);
```

```text
["Ann", "Zoe"]
```

To get an independent copy, make a new list: `var copy = party.map((g) => g);`. `==` does not compare the contents of lists.

## Nested lists

Read brackets from left to right, outermost first: `int[2][]` is an array of two lists.

```nl run
int[][] triangle = [];
for (int size = 1; size <= 3; size++) {
    int[] row = [];
    for (int i = 0; i < size; i++) { row.push(size); }
    triangle.push(row);
}
print(triangle);
```

```text
[[1], [2, 2], [3, 3, 3]]
```

## Out of range

Reading or writing past the end stops the program unless you catch it. So does `pop` on an empty list.

```nl run
int[] xs = [1];
try {
    print(xs[5]);
} catch (string problem) {
    print(problem);
}
```

```text
index 5 out of range for length 1
```

For searching, sorting, mapping and filtering, see [collections](/Nickel/standard-library/collections/).
