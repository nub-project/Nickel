---
title: char and number methods
description: Methods on char, int and the other basic types.
sidebar:
  order: 3
---

## All basic types and enums

`int`, `float`, `bool`, `char`, `string` and enums have:

| Method | Behaviour |
| --- | --- |
| `compareTo(y) -> int` | Negative, zero or positive. A `NaN` float orders last and equals itself. |
| `equals(y) -> bool` | |
| `hashCode() -> int` | |
| `toString() -> string` | |

```nl
int n = 5;
print(n.compareTo(9), " ", n.equals(5), " ", n.toString());
```

## int

| Method | Behaviour |
| --- | --- |
| `wrappingAdd(y)`, `wrappingSub(y)`, `wrappingMul(y)`, `wrappingNeg()` | Arithmetic that wraps instead of throwing. |
| `shiftRightUnsigned(n)` | Shift filling with zeros; throws when `n` is outside 0 to 63. |
| `rotateLeft(n)`, `rotateRight(n)` | Rotation; `n` is taken modulo 64. |
| `bitCount()` | Number of one bits. |

```nl
int x = 255;
print(x.bitCount(), " ", x.rotateLeft(8), " ", x.wrappingNeg(), " ", x.shiftRightUnsigned(4));
```

## char

| Method | Behaviour |
| --- | --- |
| `isLetter()`, `isUpper()`, `isLower()` | Know the letters of the blocks listed under [case mapping](/Nickel/standard-library/strings/). |
| `isDigit()` | True for every Unicode decimal digit. |
| `isWhitespace()` | True for every Unicode white space character. |
| `codePoint() -> int` | The code point. |

```nl
char c = 'Я';
print(c.isLetter(), " ", c.isUpper(), " ", c.isDigit(), " ", c.codePoint());
```
