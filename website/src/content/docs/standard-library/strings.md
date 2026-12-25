---
title: String functions
description: Built-in functions and methods on strings.
sidebar:
  order: 2
---

Positions and lengths count characters, not bytes.

| Name | Behaviour |
| --- | --- |
| `s.len() -> int` | Number of characters. |
| `s.byteLen() -> int` | Number of UTF-8 bytes. |
| `substring(s, start, count) -> string` | Part of `s`; throws when out of range. |
| `indexOf(s, needle) -> int` | Position of `needle`, or `-1`. |
| `repeat(s, times) -> string` | `s` written `times` times. |
| `contains(s, needle) -> bool` | Whether `needle` occurs. |
| `startsWith(s, prefix) -> bool` | |
| `endsWith(s, suffix) -> bool` | |
| `trim(s) -> string` | Removes Unicode white space at both ends. |
| `replace(s, old, new) -> string` | Replaces every occurrence, left to right; an empty `old` changes nothing. |
| `split(s, separator) -> string[]` | Adjacent separators give empty elements; an empty separator splits into characters. |
| `join(parts, separator) -> string` | |
| `toUpper(s) -> string` | |
| `toLower(s) -> string` | |

`len` and `byteLen` also work with `?.` on a `string?`.

```nl
string raw = "  one,two,three  ";
string[] parts = split(trim(raw), ",");
print(join(parts, " | "));
print(replace("aaa", "a", "b"), " ", repeat("-", 3));
print(contains(raw, "two"), " ", startsWith(raw, "  "), " ", endsWith(raw, "x"));
print(toUpper("привіт"), " ", indexOf("banana", "na"));
```

## Case mapping

`toUpper` and `toLower` map each character on its own, with no context rules. They change Basic Latin, Latin-1, Latin Extended-A, B and Additional, Greek, Cyrillic and Armenian. Other characters, and those whose mapping is more than one character (such as `ß`), stay as they are.
