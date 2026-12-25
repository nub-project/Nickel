---
title: std/os, std/time and std/random
description: Arguments, environment, exit codes, clocks and random numbers.
sidebar:
  order: 7
---

## std/os

```nl
import { args, env, exit } from "std/os";

string[] given = args();
if (given.len() == 0) {
    print("usage: greet <name>");
    exit(2);
}
print(env("GREETING") ?? "Hello", ", ", given[0]);
```

```sh
nickel greet.nl -- Ann
```

| Name | What it does |
| --- | --- |
| `args() -> string[]` | the arguments, without the program name |
| `env(name) -> string?` | an environment variable, or `null` |
| `exit(code)` | end now with this exit code |

`exit` flushes what was printed and skips every `finally` block.

## std/time

To measure how long something takes, use the monotonic clock. The wall clock can jump when the system time is adjusted.

```nl
import { nowMillis, monotonicNanos, sleep } from "std/time";

int start = monotonicNanos();
sleep(100);
print("took ", (monotonicNanos() - start) / 1000000, " ms");
print("Unix time: ", nowMillis());
```

| Name | What it does |
| --- | --- |
| `nowMillis() -> int` | milliseconds since 1970 (Unix time) |
| `monotonicNanos() -> int` | a clock that never goes back; only differences mean something |
| `sleep(ms)` | wait at least this long |

## std/random

`Random.create()` gives a different sequence each run. `new Random(seed)` gives the same one every time, on every platform, so tests and simulations can be repeated.

```nl run
import { Random, shuffle } from "std/random";

Random first = new Random(7);
Random second = new Random(7);
print(first.nextInt(100) == second.nextInt(100));

Random random = Random.create();
int die = random.nextRange(1, 6);
print(die >= 1 && die <= 6);

int[] cards = [1, 2, 3];
shuffle(random, cards);
cards.sort();
print(cards);
```

```text
true
true
[1, 2, 3]
```

| Name | Result |
| --- | --- |
| `r.nextInt(max)` | from 0 up to but not including `max`, which must be positive |
| `r.nextRange(low, high)` | from `low` to `high`, both included |
| `r.nextFloat()` | from 0.0 up to but not including 1.0 |
| `r.nextBool()` | |
| `shuffle(r, list)` | reorder the list in place |

The generator (xoshiro256\*\*) is predictable. Do not use it for passwords, keys or tokens.
