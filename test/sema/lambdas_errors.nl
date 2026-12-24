func apply<T, R>(T x, func(T) -> R f) -> R { return f(x); }
func flip<T, R>(func(T) -> R f, T x) -> R { return f(x); }
func make<R>(func() -> R f) -> R { return f(); }
func run(func(int) -> int f) -> int { return f(1); }

class Holder {
    public func(int) -> int run;
    public final int fixed;
    public constructor() {
        var set = () => { this.fixed = 1; };
        this.run = (x) => x;
    }
}

// no function type is expected and no types are written
var a = (x) => x;
int b = (x) => x;
var c = ((x) => x)(5);
print((x) => x);

// a parameter type that cannot be known
flip((x) => x, 1);

// a body that does not give the expected type
func(int) -> int d = (x) => "s";
func(int) -> int e = (x) => { return "s"; };
func(int) -> int f = (x) => { print(x); };
func(int) -> int g = (x) => { return; };
func(int) -> void h = (x) => { return x; };
run((x) => x > 0);
func pick() -> func(int) -> string { return (x) => x; }
Holder holder = new Holder();
holder.run = (x) => 1.5;
int i = apply(1, (x) => "s");

// wrong number of parameters
func(int) -> int j = (x, y) => x;
run(() => 1);
apply(1, (x, y) => x);

// written types that differ from the expected ones
func(int) -> int k = (float x) => 1;
apply(1, (string s) => s);
var l = (Nope x) => x;

// results that cannot be told
var m = () => null;
var n = (int x) => {
    if (x > 0) {
        return "a";
    }
    return 1;
};
var o = (int x) => {
    if (x > 0) {
        return 1;
    }
};
var p = (int x) => {
    if (x > 0) {
        return;
    }
    return x;
};
apply(1, (x) => print(x));

// the body is checked like a function body
var q = (int x) => missing;
apply(1, (x) => x.nothing);
while (true) {
    var r = () => { break; };
    break;
}
var s = (int x, int x) => 1;
var t = (int a) => 1; // a global has this name

// a lambda can change a captured variable whenever something is called
func later(string? text) -> int {
    var clear = () => { text = null; };
    if (text != null) {
        clear();
        return text.len();
    }
    return 0;
}
func everywhere(string? text, bool flag) {
    var clear = () => { text = null; };
    var one = () => { text = null; return 1; };
    if (text != null) {
        if (flag) {
            clear();
        }
        text.len();
        while (flag) {
            text.len();
            clear();
        }
        int sum = 1 + one();
        text.len();
    }
}
class Runner {
    public constructor(func() action) { action(); }
}
func constructed(string? text) {
    var clear = () => { text = null; };
    if (text != null) {
        Runner r = new Runner(clear);
        text.len();
    }
}
func deeper() {
    var outer = () => {
        string? local = "a";
        var clear = () => { local = null; };
        if (local != null) {
            clear();
            local.len();
        }
    };
}
// and it does not see what was known outside
func inside(string? text) {
    if (text != null) {
        var u = () => text.len();
    }
}
