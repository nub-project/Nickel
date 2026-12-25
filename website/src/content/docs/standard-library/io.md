---
title: std/io
description: Reading and writing files.
sidebar:
  order: 9
---

Every failure throws an `IoError`, a class with a `message` field.

| Name | Behaviour |
| --- | --- |
| `readFile(path) -> string` | The whole file. |
| `writeFile(path, text)` | Creates or replaces. |
| `appendFile(path, text)` | Appends. |
| `exists(path) -> bool` | |
| `removeFile(path)` | Deletes a file. |
| `File.open(path, mode) -> File` | Mode `"r"`, `"w"` or `"a"`. |

## File

| Method | Behaviour |
| --- | --- |
| `readLine() -> string?` | The next line without its break, `null` at the end. |
| `readAll() -> string` | The rest of the file. |
| `write(text)`, `writeLine(text)` | |
| `close()` | A second call does nothing. Using a closed file throws. |

Nothing closes a file for you. Open it before the `try`, so `finally` never sees a file that failed to open.

```nl
import { File, IoError, readFile, writeFile, appendFile, exists, removeFile } from "std/io";

writeFile("notes.txt", "one\n");
appendFile("notes.txt", "two\n");
print(readFile("notes.txt"));

File file = File.open("notes.txt", "r");
try {
    string? line = file.readLine();
    while (line != null) {
        print(line);
        line = file.readLine();
    }
} finally {
    file.close();
}

removeFile("notes.txt");
print(exists("notes.txt"));

try {
    print(readFile("missing.txt"));
} catch (IoError e) {
    print(e.message);
}
```
