---
title: Built-in functions
description: Input, output, conversions and memory.
sidebar:
  order: 1
---

Available everywhere, with no import.

| Function | Behaviour |
| --- | --- |
| `print(values...)` | Writes the arguments with nothing between them and ends the line. |
| `input() -> string` | Reads a line. |
| `toString(x) -> string` | The text `print` writes for `x`. |
| `toInt(string s) -> int` | Reads a number; throws when `s` is not one. |
| `toFloat(string s) -> float` | The same for `float`. |
| `charFromCodePoint(int n) -> char` | Throws when `n` is negative, above `0x10FFFF` or a surrogate. |
| `gc()` | Runs the garbage collector. |
| `memoryUsed() -> int` | Bytes of heap in use. |

```nl
string line = toString(12) + "!";
char letter = charFromCodePoint(0x44F);
print(line, " ", toInt("7") + 1, " ", toFloat("2.5"), " ", letter);
```

See also the [string functions](/Nickel/standard-library/strings/) and [assertions](/Nickel/standard-library/assertions/).
