---
title: Building from source
description: Build the Nickel compiler.
sidebar:
  order: 5
---

You need a C++20 compiler (GCC or Clang), CMake 3.20 or later, Ninja, Git, and the [tools Nickel itself needs](/Nickel/getting-started/installation/).

```sh
git clone https://github.com/nub-project/Nickel.git
cd Nickel
cmake -S . -B build -G Ninja
cmake --build build
```

The compiler is `build/nickel` (`build\nickel.exe` on Windows).

Run the tests with:

```sh
ctest --test-dir build --output-on-failure
```
