---
title: nickel format
description: The source formatter.
sidebar:
  order: 1
---

`nickel format <file-or-folder>...` rewrites `.nl` files in place; folders are searched recursively. Only the white space between tokens changes, so the meaning stays the same and comments are kept. A file that does not parse is reported and left alone.

| Option | Behaviour |
| --- | --- |
| `--check` | Rewrite nothing and list the files that would change. |
| `--stdout` | Print the formatted version of one file. |
| `-` | In place of a path: format standard input to standard output. |

The exit code is 1 when `--check` lists a file or a file fails, and 2 for a usage error.

## .editorconfig

Options come from the `.editorconfig` files going up from each file (for standard input, from the current folder) until one with `root = true`. The nearer file wins. The sections read are `[*]`, `[**]`, `[*.nl]` and `[*.{nl,txt}]`.

| Key | Default | Other values |
| --- | --- | --- |
| `indent_style` | `space` | `tab` |
| `indent_size` | `4` | a number, or `tab` to use `tab_width` |
| `tab_width` | not set | a number; used with `indent_style = tab` or `indent_size = tab` |
| `max_line_length` | `120` | a number, `off` |
| `end_of_line` | `lf` | `crlf` |
| `insert_final_newline` | `true` | `false` |
| `trim_trailing_whitespace` | `true` | `false` |
| `nickel_brace_style` | `same_line` | `next_line` |

```ini
root = true

[*.nl]
indent_size = 2
nickel_brace_style = next_line
```
