func apply<T, R>(T x, func(T) -> R f) -> R { return f(x); }
func map<T, R>(T[] xs, func(T) -> R f) -> R[] {
    R[] out = [];
    for (var x in xs) {
        out.push(f(x));
    }
    return out;
}
func fold<T, A>(T[] xs, A first, func(A, T) -> A f) -> A { return first; }
func make<R>(func() -> R f) -> R { return f(); }
func maybe<T>(T x, func(T) -> T? f) -> T? { return f(x); }

class Base {}
class Child extends Base {}

class Holder {
    public func(int) -> int run;
    public (func(int) -> int)? later;
    public static func(int) -> int shared = (x) => x;
}

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public func text() -> string { return apply(this.item, (T x) => "box"); }
}

// parameter types from the expected type: assignment
func(int) -> int double = (x) => x * 2;
double = (x) => x + 1;
(func(int) -> int)? optional = (x) => x;
optional = (x) => x;
func(int) -> int chosen = optional ?? (x) => x;
(func(int) -> int)[] table = [(x) => x, (x) => -x];
table.push((x) => x);
table[0] = (x) => x;

// argument, return, field
func run(func(int) -> int f) -> int { return f(1); }
int ran = run((x) => x * 3);
func pick() -> func(int) -> int { return (x) => x; }
Holder holder = Holder { run: (x) => x, later: (x) => x };
holder.later = (x) => x;

// written types when there is no expected type
var add = (int a, int b) => a + b;
int sum = add(1, 2);
var hello = () => { print("hi"); };
var early = (int n) => {
    if (n > 0) {
        return;
    }
    print(n);
};
var named = (int n) => {
    if (n > 0) {
        return "positive";
    }
    return null;
};
string? name = named(1);
var mixed = (int n) => {
    if (n > 0) {
        return 1.5;
    }
    return n;
};
float wide = mixed(1);

// the result has the expected type, not the type of the body
func(int) -> float half = (x) => x;
func() -> Base child = () => new_child();
func new_child() -> Child { return Child {}; }
func() -> string? nothing = () => null;
func(int) -> void ignore = (x) => x + 1;
func(int) -> int block = (x) => {
    int y = x * 2;
    return y;
};
func(int) -> int thrower = (x) => { throw "no"; };

// generic inference, left to right
int[] numbers = [1, 2, 3];
string[] texts = map(numbers, (x) => x.toString());
int[] lengths = map(texts, (s) => s.len());
int[] blocks = map(numbers, (x) => {
    return x + 1;
});
float total = fold(numbers, 0.0, (acc, x) => acc + x);
string applied = apply(3, (x) => x.toString());
int written = apply(3, (int x) => x);
int made = make(() => 1);
int? found = maybe(1, (x) => x);
int explicitArgs = apply<int, int>(1, (x) => x);
int[][] nested = map(numbers, (x) => map(numbers, (y) => x + y));

func same<T>(T value) -> T { return apply(value, (v) => v); }
int kept = same(1);
Box<int> box = new Box<int>(1);
string boxed = box.text();

// capture, nesting and self calls through a variable
int count = 0;
var increment = () => { count += 1; };
var adder = (int x) => (int y) => x + y;
int three = adder(1)(2);
func recursion() {
    (func(int) -> int)? self = null;
    self = (n) => {
        if (n > 0 && self != null) {
            return self(n - 1);
        }
        return 0;
    };
}

func loops() {
    for (int i = 0; i < 3; i++) {
        var f = () => {
            while (true) {
                break;
            }
            return i;
        };
    }
}

// narrowing survives when no lambda assigns the variable
func narrowed(string? s) -> int {
    var f = () => 1;
    if (s != null) {
        f();
        return s.len();
    }
    return 0;
}

// a lambda's own variables are narrowed as usual, and so is a copy of a captured one
func copies(string? text) {
    var f = (string? given) => {
        string? own = "a";
        own = given;
        given = own;
        if (own != null && given != null) {
            own.len();
            given.len();
        }
    };
    var clear = () => { text = null; };
    string? copy = text;
    if (copy != null) {
        clear();
        copy.len();
    }
}
// the same name in another function is another variable
func untouched(string? text) -> int {
    if (text != null) {
        return text.len();
    }
    return 0;
}
