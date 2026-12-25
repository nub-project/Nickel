---
title: Language tour
description: The whole language on one page, enough to start writing correct programs.
sidebar:
  order: 0
---

This page walks through the language quickly. Each section links to the page that explains it in full. If you know C#, TypeScript or Python, most of it will look familiar, and [the differences](#differences-that-catch-people-out) are worth a minute.

## Values and variables

A program is a list of statements that run from top to bottom. There is no `main` function.

```nl run
int count = 3;
float price = 2.5;
string name = "tea";
var total = price * count;          // var takes the type of the value
const string CURRENCY = "UAH";      // cannot be assigned again

print(`${count} x ${name} = ${total} ${CURRENCY}`);
```

```text
3 x tea = 7.5 UAH
```

The basic types are `int` (64 bits), `float`, `bool`, `string` and `char`. An `int` turns into a `float` where one is expected; nothing else converts by itself. See [values and types](/Nickel/language/values-and-types/).

## Control flow

```nl run
for (int i = 1; i <= 4; i++) {
    if (i == 1) {
        print(i, " is one");
    } elif (i % 2 == 0) {
        print(i, " is even");
    } else {
        print(i, " is odd");
    }
}

for (var word in ["go", "stop", "wait"]) {
    var meaning = switch (word) {
        case "go": "green",
        case "stop": "red",
        default: "yellow"
    };
    print(word, " = ", meaning);
}
```

```text
1 is one
2 is even
3 is odd
4 is even
go = green
stop = red
wait = yellow
```

Braces are always required, and `switch` never falls through. See [control flow](/Nickel/language/control-flow/).

## Functions and lambdas

```nl run
func average(int[] values) -> float {
    float sum = 0;
    for (var value in values) { sum += value; }
    return sum / values.len();
}

int[] marks = [8, 11, 6, 10];
print(average(marks));
print(marks.filter((m) => m >= 8).map((m) => m * 2));
```

```text
8.75
[16, 22, 20]
```

Parameters and results are always typed. Lambdas capture the variables around them. See [functions](/Nickel/language/functions/).

## Collections

`int[]` is a list that grows, `int[3]` is an array of fixed length, and `Map` and `Set` are built in.

```nl run
string[] queue = ["Ann", "Bob"];
queue.push("Cid");

Map<string, int> visits = new Map<string, int>();
for (var name in ["Ann", "Cid", "Ann"]) {
    visits.put(name, (visits.get(name) ?? 0) + 1);
}

for (var name in queue) {
    print(name, ": ", visits.get(name) ?? 0);
}
```

```text
Ann: 2
Bob: 0
Cid: 1
```

See [arrays and lists](/Nickel/language/arrays-and-lists/) and [collections](/Nickel/standard-library/collections/).

## Classes, structs and interfaces

A class is shared by reference. A struct is copied. Both can implement interfaces.

```nl run
interface Shape {
    func area() -> float;
}

class Circle implements Shape {
    float radius;
    public constructor(float radius) { this.radius = radius; }
    public func area() -> float { return 3.14 * this.radius * this.radius; }
}

struct Rect implements Shape {
    public float width;
    public float height;
    public func area() -> float { return this.width * this.height; }
}

Shape[] shapes = [];
shapes.push(new Circle(1));
shapes.push(Rect { width: 2, height: 3 });
for (var shape in shapes) { print(shape.area()); }
```

```text
3.14
6
```

A class with a constructor is created with `new`; a class or struct without one is created with a literal. See [classes](/Nickel/language/classes/), [structs](/Nickel/language/structs/) and [inheritance and interfaces](/Nickel/language/inheritance/).

## Missing values

A type holds `null` only when it ends in `?`, and the compiler makes you deal with it.

```nl run
func find(string[] names, string wanted) -> int? {
    for (int i = 0; i < names.len(); i++) {
        if (names[i] == wanted) { return i; }
    }
    return null;
}

int? position = find(["a", "b"], "b");
if (position != null) {
    print("found at ", position + 1);   // position is an int here
}
print(find(["a"], "z") ?? -1);
```

```text
found at 2
-1
```

See [nullable types](/Nickel/language/nullable-types/).

## Errors

```nl run
func divide(int a, int b) -> int {
    if (b == 0) { throw "cannot divide by zero"; }
    return a / b;
}

try {
    print(divide(7, 2));
    print(divide(1, 0));
} catch (string message) {
    print("error: ", message);
}
```

```text
3
error: cannot divide by zero
```

Runtime errors, such as an index out of range, are caught the same way. See [errors](/Nickel/language/errors/).

## Differences that catch people out

| In Nickel | Instead of |
| --- | --- |
| `trim(s)`, `split(s, ",")`: string helpers are functions | `s.trim()` |
| `xs.push(1)`, `xs.len()`: list operations are methods | `push(xs, 1)`, `len(xs)` |
| `elif` | `else if` |
| A `switch` expression | `a ? b : c` |
| A name cannot be declared again while an outer one is visible | shadowing |
| Class members are private unless marked `public` or `protected` | public by default |
| `func name(int x) -> int` | `int name(int x)` |
| `x++` only as a suffix | `++x` |

Semicolons are required, and every statement inside `if`, `while` and `for` needs braces.
