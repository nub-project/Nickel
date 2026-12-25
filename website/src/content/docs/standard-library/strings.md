---
title: String functions
description: Every built-in function and method on strings.
sidebar:
  order: 1
---

All positions and lengths count characters. How strings work is explained in [strings and characters](/Nickel/language/strings/).

```nl run
string path = "docs/guide.md";

print(endsWith(path, ".md"), " ", startsWith(path, "docs/"));
var parts = split(path, "/");
print(parts[parts.len() - 1]);
print(substring(path, 0, indexOf(path, "/")));
print(repeat("=", 10));
```

```text
true true
guide.md
docs
==========
```

## Reference

| Name | Result |
| --- | --- |
| `s.len() -> int` | number of characters |
| `s.byteLen() -> int` | number of UTF-8 bytes |
| `substring(s, start, count) -> string` | `count` characters from `start`; throws when out of range |
| `indexOf(s, needle) -> int` | first position of `needle`, or `-1` |
| `contains(s, needle) -> bool` | whether `needle` occurs |
| `startsWith(s, prefix) -> bool` | |
| `endsWith(s, suffix) -> bool` | |
| `trim(s) -> string` | without white space at both ends |
| `replace(s, old, new) -> string` | every occurrence replaced, left to right; an empty `old` changes nothing |
| `split(s, separator) -> string[]` | the pieces; an empty separator gives single characters |
| `join(parts, separator) -> string` | the pieces put together |
| `repeat(s, times) -> string` | `s` written `times` times |
| `toUpper(s) -> string`, `toLower(s) -> string` | case changed |

`len` and `byteLen` are methods and work with `?.` on a `string?`. The rest are functions.

`split` keeps empty pieces: `split("a,,b", ",")` has three elements, and splitting an empty string gives one empty element.

## Case conversion

`toUpper` and `toLower` convert one character at a time, without language rules. They cover Latin (including Latin-1 and the extended blocks), Greek, Cyrillic and Armenian. Other characters stay as they are, and so do those that would become two characters, such as `ß` in upper case.
