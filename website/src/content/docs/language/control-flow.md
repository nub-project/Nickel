---
title: Control flow
description: if, loops, switch statements and switch expressions.
sidebar:
  order: 3
---

Conditions go in parentheses, bodies go in braces, and a condition must be a `bool`. `if (count)` does not compile; write `if (count != 0)`.

## if, elif, else

```nl run
int score = 72;
if (score >= 90) {
    print("great");
} elif (score >= 60) {
    print("passed");
} else {
    print("failed");
}
```

```text
passed
```

## Loops

Use `for`-`in` to visit every element of a list or every character of a string, a C-style `for` when you need the index, and `while` when the end is not known in advance.

```nl run
for (var name in ["Ann", "Bob"]) {
    print(name);
}

for (int i = 0; i < 10; i++) {
    if (i == 1) { continue; }   // skip this one
    if (i == 3) { break; }      // stop the loop
    print(i);
}

int n = 40;
while (n % 2 == 0) {
    n /= 2;
}
print(n);
```

```text
Ann
Bob
0
2
5
```

## switch

A `switch` compares one value against each `case` in order and runs the block of the first that is equal. It never falls through, so there is no `break` to forget. One case can list several values.

```nl run
func react(string command) {
    switch (command) {
        case "go", "start": { print("moving"); }
        case "stop": { print("stopped"); }
        default: { print("what is ", command, "?"); }
    }
}

react("start");
react("jump");
```

```text
moving
what is jump?
```

It works on `int`, `char`, `string`, `bool` and [enums](/Nickel/language/enums/). `default` comes last.

## switch expressions

When the goal is to pick a value, write `switch` as an expression. Each arm is a single expression, and the arms are separated by commas.

```nl run
for (int sides = 3; sides <= 5; sides++) {
    var shape = switch (sides) {
        case 3: "triangle",
        case 4: "square",
        default: "polygon"
    };
    print(sides, ": ", shape);
}
```

```text
3: triangle
4: square
5: polygon
```

An expression must always produce a value, so it needs `default` unless it names every value of an enum. All arms must have the same type.
