---
title: Modules
description: Splitting a program into files with export and import.
sidebar:
  order: 14
---

Each `.nl` file is a module. Nothing leaves a file unless it is marked `export`, and nothing is visible unless it is imported by name.

A program in two files, `price.nl`:

```nl-fragment
export const float VAT = 0.2;

export func withVat(float net) -> float {
    return net + net * VAT;
}

func round2(float x) -> float { return x; }   // private to this file
```

and `main.nl`:

```nl-fragment
import { withVat, VAT as taxRate } from "./price.nl";

print(withVat(100), " at ", taxRate);
```

`nickel main.nl` compiles both into one executable. You name only the main file.

## Paths

A path starting with `./` or `../` is a file, relative to the file that imports it, and ends in `.nl`. Any other path names a [standard library module](/Nickel/standard-library/):

```nl run
import { sqrt, PI } from "std/math";

print(sqrt(16), " ", PI > 3);
```

```text
4 true
```

## Rules

- `func`, `class`, `struct`, `interface`, `enum`, `const` and `extern func` can be exported. Variables cannot.
- Only the main file has statements that run. Other files hold declarations, and their variable initializers run first.
- A module is loaded once, however many files import it.
- Two files cannot import each other, directly or through others.
- What a file imports is not exported onward. Import it from where it is declared.
- `as` renames on the way in, which resolves clashes between two modules.
