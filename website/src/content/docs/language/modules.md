---
title: Modules
description: Splitting a program into files.
sidebar:
  order: 9
---

`export` makes a `func`, `class`, `struct`, `interface`, `enum`, `const` or `extern func` visible to other files. `import` names what you take, optionally under a new name with `as`.

`geometry.nl`:

```nl-fragment
export struct Point {
    public float x;
    public float y;
}

export func origin() -> Point {
    return Point { x: 0, y: 0 };
}
```

`main.nl`:

```nl-fragment
import { Point, origin as zero } from "./geometry.nl";

Point p = zero();
print(p.x);
```

A path that starts with `./` or `../` is a file relative to the importing one and ends in `.nl`. Any other path is a [standard library module](/Nickel/standard-library/):

```nl
import { sqrt } from "std/math";

print(sqrt(16));
```

## Rules

- A module is loaded once, however often it is imported. An import cycle is an error.
- Statements may appear at the top level only in the main file. Other files hold imports and declarations.
- An imported name is not exported on.
