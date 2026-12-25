---
title: std/random
description: Pseudo-random numbers.
sidebar:
  order: 12
---

The generator is xoshiro256\*\*. The same seed gives the same sequence on every platform. It is predictable: do not use it for secrets.

| Name | Behaviour |
| --- | --- |
| `new Random(seed)` | A generator with a fixed seed. |
| `Random.create()` | Seeded from the clock. |
| `r.nextInt(max) -> int` | In `[0, max)`; throws for `max <= 0`. |
| `r.nextRange(low, high) -> int` | Includes both ends; throws when `low > high`. |
| `r.nextFloat() -> float` | In `[0, 1)`. |
| `r.nextBool() -> bool` | |
| `shuffle(r, xs)` | Puts a list in random order, in place. |

```nl
import { Random, shuffle } from "std/random";

Random random = new Random(42);
print(random.nextInt(10), " ", random.nextRange(1, 6), " ", random.nextFloat(), " ", random.nextBool());

int[] cards = [1, 2, 3, 4, 5];
shuffle(Random.create(), cards);
print(cards);
```
