---
title: std/time
description: Clocks and sleeping.
sidebar:
  order: 11
---

| Name | Behaviour |
| --- | --- |
| `nowMillis() -> int` | Unix time in milliseconds. Follows the system clock, which can be set back. |
| `monotonicNanos() -> int` | Never goes back. Only differences mean anything. |
| `sleep(ms)` | Waits at least `ms` milliseconds; zero or less returns at once. |

```nl
import { nowMillis, monotonicNanos, sleep } from "std/time";

int start = monotonicNanos();
sleep(10);
print((monotonicNanos() - start) / 1000000, " ms, now ", nowMillis());
```
