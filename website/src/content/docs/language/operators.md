---
title: Operators
description: Operators, precedence and integer arithmetic.
sidebar:
  order: 3
---

From the tightest to the loosest:

| Operators | Meaning |
| --- | --- |
| `-x` `!x` `~x` | negation, logical not, bit not |
| `*` `/` `%` | multiply, divide, remainder |
| `+` `-` | add (also joins strings), subtract |
| `<<` `>>` | shifts; `>>` keeps the sign |
| `&` then `^` then `\|` | bit and, xor, or |
| `<` `>` `<=` `>=` | comparison |
| `==` `!=` | equality |
| `&&` then `\|\|` | logical and, or |
| `??` | the right side when the left is `null` |
| `=` `+=` `-=` `*=` `/=` `&=` `\|=` `^=` `<<=` `>>=` | assignment |

`x++` and `x--` exist only after the operand. There is no conditional operator `?:`; use a [`switch` expression](/Nickel/language/control-flow/).

Bitwise operators work only on `int` and bind tighter than comparisons, unlike in C:

```nl
int flags = 6;
print(flags & 2 == 2);
print(1 << 4);
print(~0);
```

## Overflow

Integer arithmetic that does not fit in 64 bits throws `integer overflow`, and division by zero is an error too. Both can be [caught](/Nickel/language/errors/).

```nl
int big = 9223372036854775807;
try {
    print(big + 1);
} catch (string e) {
    print(e);
}
print(big.wrappingAdd(1));
```

When wrapping is what you want, use the [`int` methods](/Nickel/standard-library/chars-and-numbers/).
