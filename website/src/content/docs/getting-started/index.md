---
title: Getting started
description: Where to begin with Nickel.
sidebar:
  label: Overview
  order: 0
---

Nickel is a compiled language with static types and a garbage collector. You write `.nl` files, and the `nickel` command checks them and turns them into a native executable. You get the errors of a typed language before the program runs, and you never free memory yourself.

```nl run
Map<string, int> stock = new Map<string, int>();
stock.put("apple", 4);
stock.put("pear", 0);

for (var item in stock.entries()) {
    if (item.value == 0) {
        print(item.key, " has run out");
    }
}
```

```text
pear has run out
```

Pick the path that suits you:

1. [Install Nickel](/Nickel/getting-started/installation/), then [write a first program](/Nickel/getting-started/first-program/).
2. Follow the [tutorial](/Nickel/getting-started/tutorial/) to build a small program with a file, a `Map`, error handling and tests.
3. Already comfortable with C#, TypeScript or Python? Read the [language tour](/Nickel/language/).
