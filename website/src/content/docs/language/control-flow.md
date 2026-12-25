---
title: Control flow
description: if, while, for, for-in and switch.
sidebar:
  order: 4
---

Braces are required around every body.

## if

```nl
int score = 72;
if (score >= 90) {
    print("great");
} elif (score >= 60) {
    print("passed");
} else {
    print("failed");
}
```

## Loops

```nl
int i = 0;
while (i < 3) {
    i++;
}

for (int j = 0; j < 10; j++) {
    if (j == 2) { continue; }
    if (j == 5) { break; }
    print(j);
}

for (var name in ["Ann", "Bob"]) {
    print(name);
}
```

## switch

`switch` compares one value with the values of each `case` from the top and runs the first equal one. Only that block runs: there is no fall-through. It works on `int`, `char`, `string`, `bool` and enums, and `default` comes last.

```nl
string command = "stop";
switch (command) {
    case "go", "start": { print("moving"); }
    case "stop": { print("stopped"); }
    default: { print("unknown"); }
}
```

A `switch` on an [enum](/Nickel/language/enums/) without `default` must name every value.

## switch expressions

As an expression, each arm is one expression and arms are separated by commas. It must be complete: with `default`, or with every value of an enum.

```nl
int sides = 4;
var shape = switch (sides) {
    case 3: "triangle",
    case 4: "square",
    default: "polygon"
};
print(shape);
```
