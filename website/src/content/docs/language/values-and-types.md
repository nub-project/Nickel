---
title: Values and types
description: The basic types and their literals.
sidebar:
  order: 1
---

| Type | Values | Zero value |
| --- | --- | --- |
| `int` | 64-bit signed integers | `0` |
| `float` | 64-bit floating point | `0.0` |
| `bool` | `true`, `false` | `false` |
| `string` | Unicode text | `""` |
| `char` | one Unicode code point | `'\0'` |

A variable declared without a value holds the zero value of its type.

```nl
int count = 42;
int mask = 0xFF;
int bits = 0b1010;
float ratio = 1.5;
bool done = false;
char letter = 'ї';
string city = "Київ";
print(count, " ", mask, " ", bits, " ", ratio, " ", done, " ", letter, " ", city);
```

A decimal literal must fit in `int`. A hexadecimal or binary literal is a 64-bit pattern, so `0xFFFFFFFFFFFFFFFF` is `-1`. A `float` literal has digits on both sides of the point and no exponent.

An `int` can be used where a `float` is expected. To read a number from text, use `toInt` or `toFloat`; both throw when the text is not a number.

```nl
float total = 3;
int parsed = toInt("120");
float price = toFloat("9.5");
print(total + price, " ", parsed);
```

Other types are [arrays and lists](/Nickel/language/arrays-and-lists/), [classes](/Nickel/language/classes/), [structs](/Nickel/language/structs/), [interfaces](/Nickel/language/interfaces/), [enums](/Nickel/language/enums/), [function types](/Nickel/language/function-values/) and [nullable types](/Nickel/language/nullable-types/).
