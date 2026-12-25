---
title: Enums
description: A type with a fixed list of names.
sidebar:
  order: 14
---

```nl
enum Light { Red, Yellow, Green }

func advice(Light light) -> string {
    return switch (light) {
        case Light.Red: "stop",
        case Light.Yellow: "slow down",
        case Light.Green: "go"
    };
}

for (var light in [Light.Red, Light.Green]) {
    print(light, ": ", advice(light));
}
```

A value is written `Light.Red` and prints as its name. Values are compared with `==` and `!=`; they have no numbers and no `<`, but `compareTo` follows the declaration order. An enum variable without a value starts as the first name.

A `switch` without `default` must name every value, so adding a value shows you every place to update.
