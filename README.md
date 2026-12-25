# Nickel

<p align='center'>
  <img src='assets/icon.png' alt='Nickel icon' style="width:50%">
</p>

Nickel is a statically typed, compiled programming language with a garbage collector that feels like C#, TypeScript and Python. The compiler turns a program into LLVM IR and builds a native executable.

**[Documentation](https://nub-project.github.io/Nickel/)**

## Example

```
func largest<T extends Comparable<T>>(T[] xs) -> T {
    T best = xs[0];
    for (T x in xs) {
        if (x.compareTo(best) > 0) { best = x; }
    }
    return best;
}

Map<string, int> counts = new Map<string, int>();
for (var word in ["to", "be", "or", "not", "to", "be"]) {
    counts.put(word, (counts.get(word) ?? 0) + 1);
}
for (var entry in counts.entries()) {
    print(`${entry.key}: ${entry.value}`);
}
print(largest(counts.keys())); // to
```

## Install

Download the archive for Linux or Windows from the [releases page](https://github.com/nub-project/Nickel/releases) and put `nickel` in `PATH`.

The compiler also needs `clang` (LLVM 15 or later) and a C compiler in `PATH`: `cc` on Linux, MinGW-w64 `gcc` on Windows. See [Installation](https://nub-project.github.io/Nickel/getting-started/installation/).

## First run

Save `print("Hello!");` as `hello.nl`, then:

```sh
nickel hello.nl            # build and run
nickel hello.nl -o hello   # build an executable
```

`nickel format` formats source files and `nickel test` runs tests. `nickel --help` lists every option.

## Building from source

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

## License and contributing

- [License](LICENSE)
- [Contributing guide](CONTRIBUTING.md)
- [Code of Conduct](CODE_OF_CONDUCT.md)
- [Security policy](SECURITY.md)
- [Roadmap](docs/ROADMAP.md)

Bugs and suggestions go to [GitHub issues](https://github.com/nub-project/Nickel/issues).
