---
title: Diagnostics
description: How compile errors are reported.
sidebar:
  order: 3
---

A compile error names the file, line and column, then shows the source line with a caret under the column:

```text
file.nl:3:9: error: <message>
int n = "text";
        ^
```

Columns count characters. At most 100 errors are printed. The exit code is 1.

`nickel file.nl --check` reports errors without building anything.

A runtime error that nobody catches prints `runtime error: message` and exits with 1.

The wording of messages is not part of the [compatibility promise](/Nickel/reference/compatibility/).
