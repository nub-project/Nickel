---
title: Installation
description: Install Nickel on Linux or Windows, build it from source and set up an editor.
sidebar:
  order: 1
---

Nickel does not ship its own linker. It writes LLVM IR, then calls `clang` and a C compiler to produce the executable. Install both before the first run, even if you use a prebuilt `nickel`.

## Linux

```sh
sudo apt-get install clang build-essential
```

Nickel needs `clang` 15 or later. The prebuilt binaries are built on Ubuntu 24.04, so use that, Debian 13 or a newer system; older ones ship an earlier `clang` and C library. On those, [build from source](#build-from-source) with a newer `clang` installed. Then download `nickel-vX.Y.Z-linux-x64.tar.gz` from the [releases page](https://github.com/nub-project/Nickel/releases) and unpack it:

```sh
tar -xzf nickel-vX.Y.Z-linux-x64.tar.gz
sudo cp nickel-vX.Y.Z-linux-x64/nickel /usr/local/bin/
```

The same page has builds for ARM (`linux-arm64`), and packages for Debian and Fedora based systems that install the dependencies for you:

```sh
sudo apt-get install ./nickel-vX.Y.Z-linux-x64.deb
sudo dnf install ./nickel-vX.Y.Z-linux-x64.rpm
```

## Windows

1. Install [LLVM](https://releases.llvm.org/) for `clang`.
2. Install a MinGW-w64 `gcc`, for example from [MSYS2](https://www.msys2.org/) or [Strawberry Perl](https://strawberryperl.com/). MSVC is not supported.
3. Download `nickel-vX.Y.Z-windows-x64.zip` from the [releases page](https://github.com/nub-project/Nickel/releases) and unpack it.
4. Add the folders with `clang.exe`, `gcc.exe` and `nickel.exe` to `PATH`.

## Check that it works

Save this line as `check.nl` in a text editor:

```nl
print("ready");
```

Then run:

```sh
nickel --version
nickel check.nl
```

`--version` only proves that `nickel` is found. Running `check.nl` also proves that `clang` and the C compiler are. When one of them is missing you see `error: building the executable failed (needs clang and a C compiler in PATH)`.

## Build from source

You also need a C++20 compiler (GCC or Clang), CMake 3.20 or later, Ninja and Git.

```sh
git clone https://github.com/nub-project/Nickel.git
cd Nickel
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

The compiler is `build/nickel`, or `build\nickel.exe` on Windows. The last command runs the test suite and is optional.

## Editor support

There is a [VS Code extension](https://github.com/NikitaBerezhnyj/NikLang_Language_Support_for_VS_Code) with syntax highlighting for `.nl` files. It still carries the former name of the language, NikLang. Any editor can use [`nickel format`](/Nickel/tools/format/) as its formatter.
