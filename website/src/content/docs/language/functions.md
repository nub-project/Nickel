---
title: Functions, lambdas and closures
description: Declaring functions, passing them around and capturing variables.
sidebar:
  order: 4
---

A function declares the type of every parameter, and the result after `->`. Leave the arrow out when it returns nothing.

```nl run
func rectangle(int width, int height) -> int {
    return width * height;
}

func report(string label, int value) {
    print(label, " = ", value);
}

report("area", rectangle(3, 4));
```

```text
area = 12
```

The order of declarations does not matter: a function can be called above its definition, and two functions can call each other. A function can read the top-level variables of its file. Recursion that never ends throws `stack overflow`, which can be caught.

Parameters have no default values. Two functions, or two methods of a class, cannot share a name; only [constructors](/Nickel/language/classes/#constructor-or-literal) can be declared several times.

## Functions as values

The type of a function is written `func(int, int) -> int`. The name of your own top-level function is a value of that type, so you can pass it on.

```nl run
func double(int x) -> int { return x * 2; }

func twice(func(int) -> int f, int value) -> int {
    return f(f(value));
}

print(twice(double, 5));
```

```text
20
```

Built-in functions, generic functions and methods are not values. Wrap one in a lambda when you need to pass it.

## Lambdas

A lambda is a function written in place. `(x) => expression` returns the expression; `(x) => { ... }` is a block with its own `return`.

```nl run
int[] prices = [30, 5, 18];

var cheap = prices.filter((p) => p < 20);
var labels = prices.map((p) => `${p} UAH`);
prices.sortBy((a, b) => a - b);

print(cheap);
print(labels);
print(prices);
```

```text
[5, 18]
["30 UAH", "5 UAH", "18 UAH"]
[5, 18, 30]
```

You can leave out the parameter types when the place expects a particular function type, as `filter` does. With `var` there is nothing to take them from, so write them: `var square = (int n) => n * n;`.

## Closures

A lambda keeps access to the variables around it. It shares them with the surrounding code instead of copying them, even after that code has returned.

```nl run
func makeCounter() -> func() -> int {
    int count = 0;
    return () => {
        count++;
        return count;
    };
}

func() -> int next = makeCounter();
next();
print(next());

int limit = 10;
var below = (int x) => x < limit;
limit = 3;
print(below(5));
```

```text
2
false
```

In a `for`-`in` loop each pass has its own loop variable. A C-style `for` has one variable for the whole loop, which every lambda made inside it shares.

Two limits: a lambda cannot use `this` of a struct, and a captured variable that the lambda assigns is not [narrowed](/Nickel/language/nullable-types/) from `T?`.
