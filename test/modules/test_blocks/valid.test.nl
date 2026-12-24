import { twice } from "./math.nl";

const int base = 20;

func next(int x) -> int {
    return x + 1;
}

test "imports and local declarations" {
    int n = next(twice(base));
    print(n);
}

test "a block is a function without a result" {
    var add = (int a) => a + base;
    if (add(1) > 0) {
        return;
    }
}

test "" {}

test "a generic call" {
    print(same<int>(1));
}

func same<T>(T x) -> T {
    return x;
}
