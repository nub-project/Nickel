---
title: A first program
description: Write, run and build a Nickel program.
sidebar:
  order: 2
---

Save this as `hello.nl`:

```nl run
string name = "world";
print(`Hello, ${name}!`);
```

```text
Hello, world!
```

Run it:

```sh
nickel hello.nl
```

Or build an executable and start it yourself:

```sh
nickel hello.nl -o hello
./hello
```

## A little more

Statements outside functions run from top to bottom when the program starts. Functions may be called before they are declared.

```nl
for (int i = 0; i < 10; i++) {
    print(`fib(${i}) = ${fib(i)}`);
}

func fib(int n) -> int {
    if (n < 2) { return n; }
    return fib(n - 1) + fib(n - 2);
}
```

Next: [the command line](/Nickel/getting-started/command-line/) or the [language reference](/Nickel/language/values-and-types/).
