---
title: "Tutorial: an expense report"
description: Build a small program with a file, a Map, error handling, a module and tests.
sidebar:
  order: 3
---

We will write a program that reads expenses from a file and prints how much went to each category. It takes four steps.

## 1. Describe the data

The input file has one expense per line, a category and an amount:

```text
food,120
transport,40
food,85
oops
```

One expense is a small bundle of two values, which makes it a good [struct](/Nickel/language/structs/):

```nl-fragment
struct Expense {
    public string category;
    public int amount;
}
```

## 2. Parse a line, and reject bad ones

A line may be wrong. There are two ways to say so: throw an error, or return `null`. A bad line is something we expect and want to skip, so the function returns `Expense?`, a value that may be missing.

```nl run
struct Expense {
    public string category;
    public int amount;
}

func parse(string line) -> Expense? {
    string[] parts = split(line, ",");
    if (parts.len() != 2) { return null; }
    try {
        return Expense { category: trim(parts[0]), amount: toInt(trim(parts[1])) };
    } catch (string problem) {
        return null;
    }
}

print(parse("food, 120")?.amount ?? 0);
print(parse("oops")?.amount ?? 0);
```

```text
120
0
```

`toInt` throws when the text is not a number; here we turn that into `null` as well. `?.` reads a field only when there is a value, and `??` supplies a fallback.

## 3. Add up by category

A `Map` from category to total does the counting. `get` returns `null` for a key that is not there yet.

```nl run
import { writeFile, readFile } from "std/io";

struct Expense {
    public string category;
    public int amount;
}

func parse(string line) -> Expense? {
    string[] parts = split(line, ",");
    if (parts.len() != 2) { return null; }
    try {
        return Expense { category: trim(parts[0]), amount: toInt(trim(parts[1])) };
    } catch (string problem) {
        return null;
    }
}

writeFile("expenses.txt", "food,120\ntransport,40\nfood,85\noops\n");

Map<string, int> totals = new Map<string, int>();
for (var line in split(trim(readFile("expenses.txt")), "\n")) {
    Expense? expense = parse(line);
    if (expense == null) {
        print("skipped: ", line);
    } else {
        totals.put(expense.category, (totals.get(expense.category) ?? 0) + expense.amount);
    }
}

for (var total in totals.entries()) {
    print(total.key, ": ", total.value);
}
```

```text
skipped: oops
food: 205
transport: 40
```

In the `else` branch the compiler knows that `expense` is not `null`, so its fields can be read directly. A `Map` lists its keys in the order they were first added.

The program writes the file itself so that you can run it as it is. A real one would take the path from the command line, with `args()` from [`std/os`](/Nickel/standard-library/system/).

## 4. Split it up and test it

Move `Expense` and `parse` into `expenses.nl` and mark them `export`:

```nl-fragment
export struct Expense {
    public string category;
    public int amount;
}

export func parse(string line) -> Expense? {
    // the body from step 2
}
```

The main file then starts with `import { Expense, parse } from "./expenses.nl";`.

Tests go in a file whose name ends in `.test.nl`, here `expenses.test.nl`:

```nl-fragment
import { parse } from "./expenses.nl";

test "reads a category and an amount" {
    assertEqual(120, parse("food, 120")?.amount ?? 0);
}

test "rejects a line without an amount" {
    assert(parse("oops") == null);
}
```

```sh
nickel test
```

```text
PASS reads a category and an amount
PASS rejects a line without an amount
2 passed, 0 failed
```

## Where to go next

- [The language tour](/Nickel/language/) shows what we did not use: classes, interfaces, generics and lambdas.
- [Testing](/Nickel/tools/testing/) covers the assertions and filtering.
