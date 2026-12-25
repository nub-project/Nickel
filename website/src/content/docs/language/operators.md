---
title: Operators
description: Precedence, integer arithmetic, overflow and bit operations.
sidebar:
  order: 2
---

The operators are the ones you know from C-family languages. From the tightest binding to the loosest:

| Operators | Meaning |
| --- | --- |
| `-x` `!x` `~x` | negate, logical not, bit not |
| `*` `/` `%` | multiply, divide, remainder |
| `+` `-` | add or join strings, subtract |
| `<<` `>>` | shift; `>>` keeps the sign |
| `&`, then `^`, then `\|` | bit and, xor, or |
| `<` `>` `<=` `>=` | compare |
| `==` `!=` | equal, not equal |
| `&&`, then `\|\|` | logical and, or |
| `??` | use the right side when the left is `null` |
| `=` `+=` `-=` `*=` `/=` `&=` `\|=` `^=` `<<=` `>>=` | assign |

There is no `?:` operator (use a [`switch` expression](/Nickel/language/control-flow/#switch-expressions)), no unary `+`, and `++` and `--` go only after the name.

`&&` and `||` stop as soon as the answer is known, so the right side can rely on the left:

```nl run
int[] xs = [];
print(xs.len() > 0 && xs[0] == 1);
```

```text
false
```

## Integer arithmetic

Division drops the fraction, rounding towards zero, and the remainder takes the sign of the left side:

```nl run
print(7 / 2, " ", -7 / 2, " ", 7 % -2);
```

```text
3 -3 1
```

A result that does not fit in 64 bits is an error instead of a silently wrong number:

```nl run
int big = 9223372036854775807;
try {
    print(big + 1);
} catch (string problem) {
    print(problem);
}
print(big.wrappingAdd(1));
```

```text
integer overflow
-9223372036854775808
```

Hashing and random number generators often need the result to wrap around. For that, `int` has [`wrappingAdd`, `wrappingSub` and `wrappingMul`](/Nickel/standard-library/chars-and-numbers/).

## Bit operations

They work on `int` only. Unlike in C, they bind tighter than comparisons, so the usual flag test needs no parentheses:

```nl run
int READ = 1 << 0;
int WRITE = 1 << 1;
int rights = READ | WRITE;

print(rights & WRITE != 0);
```

```text
true
```

A shift count outside 0 to 63 throws `shift count out of range`.
