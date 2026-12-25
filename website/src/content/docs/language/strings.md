---
title: Strings and characters
description: UTF-8 text, templates, escapes and the common string tasks.
sidebar:
  order: 5
---

Strings hold Unicode text. Lengths and positions count code points, so a Cyrillic letter counts as one, like a Latin letter. A symbol that Unicode builds from several code points, such as a family emoji, counts as several.

```nl run
string greeting = "Привіт";

print(greeting.len(), " characters, ", greeting.byteLen(), " bytes");
print(greeting[0]);
print(substring(greeting, 0, 3));
```

```text
6 characters, 12 bytes
П
При
```

`greeting[0]` is a `char`. Characters can be read by index but not changed: build a new string instead. Indexing walks the text from the start, so to visit every character, use `for`-`in` instead of an index.

## Building text

A template is written in backquotes. Each `${expression}` is converted to text, and the template may span lines.

```nl run
int items = 3;
float price = 2.5;
print(`${items} items, ${items * price} total`);
```

```text
3 items, 7.5 total
```

`+` and `+=` join strings. Both sides must be strings, so put numbers in a template or pass them through `toString`.

## Common tasks

The helpers are functions: `trim(s)`, not `s.trim()`.

```nl run
string line = "  Ann;Bob;Cid  ";

string[] names = split(trim(line), ";");
print(names);
print(join(names, " and "));
print(contains(line, "Bob"), " ", indexOf(line, "Bob"));
print(replace("2024-01-05", "-", "."));
print(toUpper("привіт"), " ", toLower("ΣΑΣ"));
```

```text
["Ann", "Bob", "Cid"]
Ann and Bob and Cid
true 6
2024.01.05
ПРИВІТ σασ
```

The full list is in [string functions](/Nickel/standard-library/strings/).

Strings compare with `== != < > <= >=`, ordered by code point. That is not dictionary order for every language.

## Characters and escapes

A `char` is written in single quotes. Its methods answer questions about it:

```nl run
int digits = 0;
for (var c in "a1b22") {
    if (c.isDigit()) { digits++; }
}
print(digits);
```

```text
3
```

| Escape | Meaning |
| --- | --- |
| `\n` `\t` `\r` | line feed, tab, carriage return |
| `\\` | a backslash |
| `\"` `\'` | quotes, in `"..."` and `'...'` |
| `` \` `` `\$` | backquote and dollar, in templates only |
| `\0` | the zero character, in a `char` only |
| `\u{X}` | the character with code point X, 1 to 6 hex digits |

Text coming from outside (input, files, C functions) is always valid UTF-8: bytes that are not are replaced with U+FFFD.
