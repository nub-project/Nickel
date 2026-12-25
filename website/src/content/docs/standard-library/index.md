---
title: What is in the library
description: Find the right function or type, built in or imported.
sidebar:
  label: Overview
  order: 0
---

Most everyday tools are built into the language and need no import. The `std/` modules hold what touches the outside world, plus math.

| I want to | Use | Import |
| --- | --- | --- |
| print, read a line, convert text to numbers | [built-in functions](#built-in-functions) | none |
| search, split, join or change text | [string functions](/Nickel/standard-library/strings/) | none |
| sort, filter or transform a list | [list methods](/Nickel/standard-library/collections/) | none |
| look values up by key, keep unique items | [`Map` and `Set`](/Nickel/standard-library/collections/) | none |
| inspect characters, wrap integer arithmetic | [char and number methods](/Nickel/standard-library/chars-and-numbers/) | none |
| make my type sortable or usable as a key | [built-in interfaces](/Nickel/standard-library/interfaces/) | none |
| check expectations | [assertions](/Nickel/tools/testing/#assertions) | none |
| square roots, rounding, trigonometry | [`std/math`](/Nickel/standard-library/math/) | yes |
| read and write files | [`std/io`](/Nickel/standard-library/io/) | yes |
| arguments, environment, exit code, time, random numbers | [`std/os`, `std/time`, `std/random`](/Nickel/standard-library/system/) | yes |

## Built-in functions

| Function | What it does |
| --- | --- |
| `print(values...)` | Writes the arguments with nothing between them, then a new line. |
| `input() -> string` | Reads one line. |
| `toString(x) -> string` | The text `print` would write. |
| `toInt(s) -> int`, `toFloat(s) -> float` | Parse a number; throw when the text is not one. |
| `charFromCodePoint(n) -> char` | The character with that number; throws when there is none. |
| `memoryUsed() -> int`, `gc()` | Heap size in bytes; run the collector. |

```nl run
string answer = "42";                 // input() would read it from the user
int n = toInt(answer);
print("double: ", toString(n * 2), ", letter: ", charFromCodePoint(65));
```

```text
double: 84, letter: A
```

You cannot declare a function or variable named after one of these functions (`print`, `input`, `toInt` and the rest of the [reserved built-ins](/Nickel/reference/grammar/#reserved-words)). Core library names such as `Map`, `Set`, `Comparable` or `assert` are different: your own declaration hides them.
