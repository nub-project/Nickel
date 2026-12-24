import { add } from "./math.nl";

int base = 40;

class Broke {
    public string message;

    public constructor(string message) {
        this.message = message;
    }
}

class Described {
    public func toString() -> string {
        return "described";
    }
}

class Silent {}

test "adds numbers" {
    print("inside a test");
    assertEqual(42, add(base, 2));
}

test "wrong sum" {
    assertEqual(3, add(1, 1));
}

test "runtime error" {
    int[] xs;
    print(xs[0]);
}

test "thrown string" {
    throw "plain text";
}

test "thrown object with a message" {
    throw new Broke("it broke");
}

test "thrown object with toString" {
    throw Described {};
}

test "thrown object without either" {
    throw Silent {};
}

test "runs after failures" {
    assert(add(2, 2) == 4);
}
