---
title: Variables and constants
description: Declarations, var, const and scopes.
sidebar:
  order: 2
---

A variable is declared with its type, or with `var`, which takes the type from the value. Variables are mutable.

```nl
int age = 30;
var title = "Nickel";
age += 1;
print(title, " ", age);
```

`var` needs a value, which cannot be `null` or an empty `[]`.

## Constants

`const` needs a value and cannot be assigned again. It is shallow: a constant list can still grow.

```nl
const int LIMIT = 3;
const var names = ["Ann"];
names.push("Bob");
print(LIMIT, " ", names);
```

## Scopes

A name is visible from its declaration to the end of the enclosing `{ }`. Names declared outside functions are visible in the whole file, but a variable may be used only after its declaration.

There is no shadowing: a name cannot be declared again while an outer declaration of it is visible. This includes function parameters and top-level variables.

```nl
func area(int width, int height) -> int {
    return width * height;
}

{
    int side = 4;
    print(area(side, side));
}
```

## Reserved names

Keywords can never be names. The built-in functions `gc`, `indexOf`, `input`, `len`, `memoryUsed`, `pop`, `print`, `push`, `repeat`, `substring`, `toFloat`, `toInt`, `toString`, `toUpper` and `toLower` cannot be declared again either, except as a field or method name. See the [grammar](/Nickel/reference/grammar/).
