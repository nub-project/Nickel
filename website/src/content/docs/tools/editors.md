---
title: Editors
description: Errors, hover, go to definition and formatting in your editor, through nickel lsp.
sidebar:
  order: 4
---

`nickel lsp` is a language server: an editor starts it and asks it about your code over the [Language Server Protocol](https://microsoft.github.io/language-server-protocol/). It uses the same checks as the compiler, so the editor and `nickel file.nl --check` report the same errors.

| Feature | What you get |
| --- | --- |
| Errors | Lexical, syntax and type errors while you type, also before you save. |
| Hover | The type of a variable or field, the signature of a function or method. |
| Go to definition | Jumps to the declaration, also in another file. The standard library is built into the compiler and has no file to open. |
| Formatting | The same result as [`nickel format`](/Nickel/tools/format/), `.editorconfig` included. |

While a file has a syntax error, hover and go to definition answer from the last version that could be read. Built-in functions such as `print` and `len` have no hover, and there is no completion yet.

## VS Code

Install the [Nickel extension](https://github.com/nub-project/Nickel_VS_Code). It starts `nickel` from `PATH`; set `nickel.path` if it is somewhere else.

## Other editors

Configure the editor's LSP client to run `nickel lsp` for `.nl` files. The server talks over standard input and output.
