---
title: char and number methods
description: Questions about characters, comparison and hashing, wrapping arithmetic and bits.
sidebar:
  order: 3
---

## Characters

```nl run
string password = "Sesame 9";
int upper = 0;
int digits = 0;
int spaces = 0;
for (var piece in split(password, "")) {
    char c = piece[0];
    if (c.isUpper()) { upper++; }
    if (c.isDigit()) { digits++; }
    if (c.isWhitespace()) { spaces++; }
}
print(upper, " ", digits, " ", spaces);
```

```text
1 1 1
```

| Method | True or result |
| --- | --- |
| `isLetter()`, `isUpper()`, `isLower()` | for letters of the scripts listed under [case conversion](/Nickel/standard-library/strings/#case-conversion) |
| `isDigit()` | a decimal digit of any script |
| `isWhitespace()` | any white space |
| `codePoint() -> int` | the number of the character |

`charFromCodePoint` goes the other way, so shifting letters looks like this:

```nl run
char letter = 'a';
print(charFromCodePoint(letter.codePoint() + 1));
```

```text
b
```

## Methods every basic type has

`int`, `float`, `bool`, `char`, `string` and enums share four methods. Generic code and the collections rely on them.

| Method | Result |
| --- | --- |
| `compareTo(y) -> int` | negative, zero or positive |
| `equals(y) -> bool` | |
| `hashCode() -> int` | |
| `toString() -> string` | |

A `NaN` float sorts after every number and equals itself in `compareTo`.

## Integer methods

Ordinary arithmetic [throws on overflow](/Nickel/language/operators/#integer-arithmetic). These do not, or work on the bits.

| Method | Result |
| --- | --- |
| `wrappingAdd(y)`, `wrappingSub(y)`, `wrappingMul(y)`, `wrappingNeg()` | the low 64 bits of the result |
| `shiftRightUnsigned(n)` | shift that fills with zeros; `n` from 0 to 63 |
| `rotateLeft(n)`, `rotateRight(n)` | rotation; `n` is taken modulo 64 |
| `bitCount()` | number of one bits |

```nl run
int x = 255;
print(x.bitCount(), " ", x.rotateLeft(8), " ", (-1).shiftRightUnsigned(60));
```

```text
8 65280 15
```
