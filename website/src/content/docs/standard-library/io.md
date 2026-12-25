---
title: std/io
description: Reading and writing files.
sidebar:
  order: 6
---

For small files, read or write everything in one call.

```nl run
import { readFile, writeFile, appendFile, exists, removeFile } from "std/io";

writeFile("notes.txt", "one\n");
appendFile("notes.txt", "two\n");
print(split(trim(readFile("notes.txt")), "\n"));
removeFile("notes.txt");
print(exists("notes.txt"));
```

```text
["one", "two"]
false
```

## Line by line

For large files, open a `File` and read one line at a time. `readLine` returns `null` at the end.

```nl run
import { File, writeFile } from "std/io";

writeFile("log.txt", "ok\nfail\nok\n");

File file = File.open("log.txt", "r");
int failures = 0;
try {
    string? line = file.readLine();
    while (line != null) {
        if (line == "fail") { failures++; }
        line = file.readLine();
    }
} finally {
    file.close();
}
print(failures);
```

```text
1
```

Open the file before the `try`. If opening fails, there is nothing to close.

## When something goes wrong

Every failure is an `IoError` with a `message`: a missing file, no permission, use of a closed file.

```nl
import { readFile, IoError } from "std/io";

try {
    print(readFile("settings.txt"));
} catch (IoError e) {
    print("cannot load settings: ", e.message);
}
```

## Reference

| Name | What it does |
| --- | --- |
| `readFile(path) -> string` | the whole file |
| `writeFile(path, text)` | create or replace |
| `appendFile(path, text)` | add at the end |
| `exists(path) -> bool` | |
| `removeFile(path)` | delete |
| `File.open(path, mode) -> File` | mode `"r"`, `"w"` or `"a"` |
| `file.readLine() -> string?` | next line without the line break |
| `file.readAll() -> string` | the rest of the file |
| `file.write(text)`, `file.writeLine(text)` | |
| `file.close()` | closing twice does nothing |

Text is read and written as UTF-8. Relative paths start from the folder the program is run in.
