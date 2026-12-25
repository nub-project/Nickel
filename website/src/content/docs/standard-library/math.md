---
title: std/math
description: Mathematical constants and functions.
sidebar:
  order: 8
---

## float

| Name | Behaviour |
| --- | --- |
| `PI`, `E` | Constants. |
| `sqrt(x)` | Square root. |
| `pow(base, exponent)` | Power. |
| `exp(x)`, `log(x)` | Exponential and natural logarithm. |
| `sin(x)`, `cos(x)`, `tan(x)` | Trigonometry, in radians. |
| `floor(x)`, `ceil(x)`, `round(x)` | Rounding; the result is a `float`. |
| `abs(x)`, `min(a, b)`, `max(a, b)` | |

## int

| Name | Behaviour |
| --- | --- |
| `absInt(x)`, `minInt(a, b)`, `maxInt(a, b)` | |
| `sign(x)` | `-1`, `0` or `1`. |
| `powInt(base, exponent)` | Throws for a negative exponent. |

```nl
import { PI, E, sqrt, pow, exp, log, sin, cos, tan, floor, ceil, round, abs, min, max } from "std/math";
import { absInt, minInt, maxInt, sign, powInt } from "std/math";

print(sqrt(2), " ", pow(2, 0.5), " ", exp(1), " ", log(E));
print(sin(PI), " ", cos(0), " ", tan(0));
print(floor(2.5), " ", ceil(2.5), " ", round(2.5));
print(abs(-1.5), " ", min(1, 2), " ", max(1, 2));
print(absInt(-3), " ", minInt(1, 2), " ", maxInt(1, 2), " ", sign(-9), " ", powInt(2, 10));
```
