---
title: A first program
description: Write, run and build a Nickel program, and read its first errors.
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

Then run it:

```sh
nickel hello.nl
```

`nickel` compiles the file, runs the result and removes it again. To keep the executable, name it with `-o`:

```sh
nickel hello.nl -o hello
./hello
```

## Add a function

Code outside functions runs from top to bottom. Functions can be declared anywhere in the file, also below the code that calls them.

```nl run
for (int i = 1; i <= 5; i++) {
    print(i, "! = ", factorial(i));
}

func factorial(int n) -> int {
    if (n <= 1) { return 1; }
    return n * factorial(n - 1);
}
```

```text
1! = 1
2! = 2
3! = 6
4! = 24
5! = 120
```

`print` writes its arguments one after another with nothing between them, so the spaces are part of the strings.

## Read input

`input()` reads one line, and `toInt` turns text into a number. `toInt` fails on text that is not a number, so catch that:

```nl
print("How old are you?");
string answer = input();

try {
    int age = toInt(trim(answer));
    print("In ten years you will be ", age + 10);
} catch (string problem) {
    print("That is not a number: ", problem);
}
```

## When the compiler says no

Errors name the file, the line and the column, and mark the spot:

```text
hello.nl:1:9: error: cannot assign 'string' to 'n' of type 'int'
int n = "text";
        ^
```

Nothing runs until every error is fixed. `nickel hello.nl --check` reports them without building.

Next, the [tutorial](/Nickel/getting-started/tutorial/) puts more of the language together.
