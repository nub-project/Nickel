---
title: Strings and text
description: UTF-8 strings, characters, templates and escapes.
sidebar:
  order: 6
---

A string is a sequence of Unicode characters stored as UTF-8. It is always valid: input that is not is repaired with U+FFFD.

`len()`, `s[i]`, `substring` and `indexOf` count characters; `byteLen()` counts bytes.

```nl
string greeting = "Привіт";
print(greeting.len());
print(greeting.byteLen());
char first = greeting[0];
print(first);
print(substring(greeting, 0, 3));
```

This prints 6, 12, `П` and `При`. `s[i]` is read-only and reading it walks the text from the start.

`+` joins two strings and `+=` appends. `== != < > <= >=` compare by code point.

## Templates

A template is written in backquotes, may span lines, and converts each `${expression}` to text.

```nl
int count = 3;
print(`count = ${count}, next = ${count + 1}`);
```

## Escapes

| Escape | Meaning |
| --- | --- |
| `\n` `\t` `\r` | line feed, tab, carriage return |
| `\\` `\"` `\'` | the character itself |
| `\0` | the zero character (only in a `char`) |
| `\u{X}` | the character with code point X, 1 to 6 hex digits |

In a template, `` \` `` and `\$` are escapes too.

```nl
char smile = '\u{1F600}';
print("line one\nline two ", smile);
```

## Helpers

`trim`, `split`, `join`, `replace`, `contains` and others are [built-in functions](/Nickel/standard-library/strings/): write `trim(s)`, not `s.trim()`.
