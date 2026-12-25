---
title: Installation
description: Install Nickel and the tools it needs on Linux and Windows.
sidebar:
  order: 1
---

Nickel turns your program into LLVM IR and then calls `clang` and a C compiler to build an executable. Both must be in `PATH`, also when you use a prebuilt binary.

## Linux

Install `clang` (15 or later) and a C compiler available as `cc`:

```sh
sudo apt-get install clang build-essential
```

Download `nickel-vX.Y.Z-linux-x64.tar.gz` from the [releases page](https://github.com/nub-project/Nickel/releases), unpack it and put the `nickel` binary somewhere in `PATH`:

```sh
tar -xzf nickel-vX.Y.Z-linux-x64.tar.gz
sudo cp nickel-vX.Y.Z-linux-x64/nickel /usr/local/bin/
```

## Windows

Install [LLVM](https://releases.llvm.org/) and a MinGW-w64 `gcc`, for example from [MSYS2](https://www.msys2.org/) or [Strawberry Perl](https://strawberryperl.com/). MSVC is not supported. Make sure `clang` and `gcc` are in `PATH`.

Download `nickel-vX.Y.Z-windows-x64.zip` from the [releases page](https://github.com/nub-project/Nickel/releases), unpack it and add the folder with `nickel.exe` to `PATH`.

## Check the installation

```sh
nickel --version
```

Next: [write a first program](/Nickel/getting-started/first-program/).
