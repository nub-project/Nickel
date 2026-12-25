---
title: std/math
description: Constants, rounding, powers and trigonometry.
sidebar:
  order: 5
---

Import the names you use.

```nl run
import { sqrt, floor, PI } from "std/math";

func distance(float x, float y) -> float {
    return sqrt(x * x + y * y);
}

print(distance(3, 4));
print(floor(PI * 100) / 100);
```

```text
5
3.14
```

`floor`, `ceil` and `round` return a `float`. There is no conversion to `int`.

## Functions on float

| Name | Result |
| --- | --- |
| `PI`, `E` | the constants |
| `sqrt(x)` | square root |
| `pow(base, exponent)` | power |
| `exp(x)`, `log(x)` | exponential, natural logarithm |
| `sin(x)`, `cos(x)`, `tan(x)` | trigonometry, in radians |
| `floor(x)`, `ceil(x)`, `round(x)` | down, up, to nearest |
| `abs(x)`, `min(a, b)`, `max(a, b)` | absolute value, smaller, larger |

## Functions on int

The integer versions have their own names, so `int` values stay `int`.

| Name | Result |
| --- | --- |
| `absInt(x)` | absolute value |
| `minInt(a, b)`, `maxInt(a, b)` | smaller, larger |
| `sign(x)` | `-1`, `0` or `1` |
| `powInt(base, exponent)` | power; throws for a negative exponent |

```nl run
import { absInt, maxInt, powInt } from "std/math";

print(absInt(-7), " ", maxInt(3, 9), " ", powInt(2, 10));
```

```text
7 9 1024
```
