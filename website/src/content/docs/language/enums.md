---
title: Enums
description: A fixed set of choices, checked by the compiler.
sidebar:
  order: 10
---

Use an enum when a value is one of a few known choices. A misspelled string compiles and fails quietly; a misspelled enum value does not compile.

```nl run
enum Status { Draft, Review, Published }

Status status = Status.Draft;
print(status);
print(status == Status.Published);
```

```text
Draft
false
```

## The compiler checks your switches

A `switch` over an enum without `default` must handle every value:

```nl run
enum Status { Draft, Review, Published }

func nextStep(Status status) -> string {
    return switch (status) {
        case Status.Draft: "write",
        case Status.Review: "wait",
        case Status.Published: "share"
    };
}

for (var status in [Status.Draft, Status.Published]) {
    print(status, " -> ", nextStep(status));
}
```

```text
Draft -> write
Published -> share
```

Add `Archived` to the enum and this function stops compiling, with `this switch does not cover Archived`. The compiler then shows you each place that needs a decision. A `default` arm would hide them, so leave it out when you want the check.

## What else they do

An enum variable declared without a value holds the first name. Values have no numbers and no `<`, but `compareTo` follows the order of declaration, which also makes a list of them sortable:

```nl
enum Size { Small, Medium, Large }

Size size;
print(size, " ", size.compareTo(Size.Large) < 0);
Size[] sizes = [Size.Large, Size.Small];
sizes.sort();
```

Enum values can be keys of a [`Map`](/Nickel/standard-library/collections/).
