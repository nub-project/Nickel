---
title: Values, variables and types
description: The basic types, var and const, conversions and scopes.
sidebar:
  order: 1
---

Every variable has one type, fixed when it is declared. You write the type, or let `var` take it from the value.

```nl run
int users = 42;
float ratio = 0.75;
bool ready = true;
char grade = 'A';
string city = "Київ";
var label = "users in " + city;     // a string

print(label, ": ", users, " ", ratio, " ", ready, " ", grade);
```

```text
users in Київ: 42 0.75 true A
```

| Type | Holds | Without a value |
| --- | --- | --- |
| `int` | a 64-bit signed integer | `0` |
| `float` | a 64-bit floating point number | `0.0` |
| `bool` | `true` or `false` | `false` |
| `char` | one Unicode code point | `'\0'` |
| `string` | [text](/Nickel/language/strings/) | `""` |

A variable declared without a value holds the value in the last column, so `int total;` is 0. `var` always needs a value, and it cannot be `null` or `[]`, because neither says what the type is.

## Writing numbers

Integers can be decimal, hexadecimal (`0xFF`) or binary (`0b1010`). A decimal literal has to fit in `int`; the other two are bit patterns, so `0xFFFFFFFFFFFFFFFF` is `-1`. A float needs digits on both sides of the point (`1.5`, not `.5`) and has no exponent form.

## Converting

An `int` is accepted wherever a `float` is expected. Everything else is explicit.

```nl run
float total = 3;                    // int to float
int age = toInt("120");             // text to number
float price = toFloat("9.5");
string text = toString(age) + "!";  // value to text

print(total / 2, " ", price + age, " ", text);
print(7 / 2, " ", 7 / 2.0);
```

```text
1.5 129.5 120!
3 3.5
```

Dividing two integers gives an integer, so make one side a float to keep the fraction. There is no conversion from `float` to `int`.

`toInt` and `toFloat` throw when the text is not a number, with a [catchable error](/Nickel/language/errors/).

## Constants

`const` fixes what a name refers to. It does not freeze the value behind it: a constant list can still grow.

```nl run
const var names = ["Ann"];
names.push("Bob");
print(names);
```

```text
["Ann", "Bob"]
```

Writing `names = [];` here is a compile error: `cannot assign to the constant 'names'`.

## Scopes

A name lives from its declaration to the closing brace around it. A name declared outside every function is visible in the whole file, though a variable can only be used after its declaration.

Nickel has no shadowing. While a name is visible you cannot declare it again, not in an inner block and not as a parameter:

```text
int x = 1;
func f(int x) { }    // error: 'x' is already declared
```

This also applies to some built-in functions: `print`, `len`, `push`, `pop`, `input`, `toString`, `substring`, `indexOf` and the others listed in the [grammar](/Nickel/reference/grammar/#reserved-words) cannot be declared as your own functions, variables or types. They can still name a field or a method.

## Other types

Built on these are [arrays and lists](/Nickel/language/arrays-and-lists/), [classes](/Nickel/language/classes/), [structs](/Nickel/language/structs/), [enums](/Nickel/language/enums/), [function types](/Nickel/language/functions/) and [nullable types](/Nickel/language/nullable-types/).
