---
title: std/os
description: Arguments, environment and exit.
sidebar:
  order: 10
---

| Name | Behaviour |
| --- | --- |
| `args() -> string[]` | The program's arguments without its name. |
| `env(name) -> string?` | An environment variable, `null` when not set. |
| `exit(code)` | Ends the program at once. Output is flushed; no `finally` block runs. |

```nl
import { args, env, exit } from "std/os";

for (var arg in args()) {
    print(arg);
}
print(env("HOME") ?? "no HOME");
exit(0);
```

With `nickel`, the arguments follow `--`:

```sh
nickel app.nl -- first second
```
