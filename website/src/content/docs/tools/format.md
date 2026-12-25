---
title: nickel format
description: Format source files and configure the style with .editorconfig.
sidebar:
  order: 2
---

`nickel format` rewrites files into one consistent layout.

```sh
nickel format .                  # every .nl file under this folder
nickel format --check src        # list files that need formatting, change nothing
nickel format --stdout app.nl    # print the result
nickel format -                  # from standard input to standard output
```

It only changes the white space between tokens, so it cannot change what a program does, and comments stay. A file with a syntax error is reported and left untouched.

`--check` exits with 1 when something needs formatting, which makes it a one-line CI step. Editors can use `-` as a format-on-save command.

## Choosing a style

The formatter reads `.editorconfig` files, from the folder of each file upwards until one says `root = true`. Nearer files win. It reads the sections `[*]`, `[**]`, `[*.nl]` and `[*.{nl,txt}]`.

```ini
root = true

[*.nl]
indent_size = 2
max_line_length = 100
nickel_brace_style = next_line
```

| Key | Default | Other values |
| --- | --- | --- |
| `indent_style` | `space` | `tab` |
| `indent_size` | `4` | a number, or `tab` to use `tab_width` |
| `tab_width` | not set | a number, used with `indent_style = tab` or `indent_size = tab` |
| `max_line_length` | `120` | a number, or `off` |
| `end_of_line` | `lf` | `crlf` |
| `insert_final_newline` | `true` | `false` |
| `trim_trailing_whitespace` | `true` | `false` |
| `nickel_brace_style` | `same_line` | `next_line` |
